#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

template <class Signature, std::size_t Capacity = 48>
class InplaceFunction;

template <class R, class... Args, std::size_t Capacity>
class InplaceFunction<R(Args...), Capacity> {
    // Everything that can be done to a callable whose type has been forgotten.
    struct VTable {
        R (*invoke)(void* self, Args&&... args);
        void (*relocate)(void* from, void* to) noexcept;  // move-constructs at `to`, then destroys `from`
        void (*destroy)(void* self) noexcept;
    };

    template <class D>
    static R invoke_as(void* self, Args&&... args) {
        D& f = *static_cast<D*>(self);
        if constexpr (std::is_void_v<R>)
            static_cast<void>(std::invoke(f, std::forward<Args>(args)...));
        else
            return std::invoke(f, std::forward<Args>(args)...);
    }

    template <class D>
    static void relocate_as(void* from, void* to) noexcept {
        D* source = static_cast<D*>(from);
        ::new (to) D(std::move(*source));
        std::destroy_at(source);
    }

    template <class D>
    static void destroy_as(void* self) noexcept {
        std::destroy_at(static_cast<D*>(self));
    }

    // One table per callable type, shared by every InplaceFunction that holds one.
    template <class D>
    static constexpr VTable kVTable{&invoke_as<D>, &relocate_as<D>, &destroy_as<D>};

public:
    InplaceFunction() noexcept = default;

    // The first condition comes first so that the others are never checked for this type itself.
    template <class F, class D = std::decay_t<F>>
        requires(!std::is_same_v<D, InplaceFunction>) &&
                (sizeof(D) <= Capacity) && (alignof(D) <= alignof(std::max_align_t)) &&
                std::is_constructible_v<D, F> && std::is_nothrow_move_constructible_v<D> &&
                std::is_invocable_r_v<R, D&, Args...>
    InplaceFunction(F&& f) {
        ::new (static_cast<void*>(buffer_)) D(std::forward<F>(f));
        vtable_ = &kVTable<D>;  // last, in case D's constructor throws
    }

    InplaceFunction(InplaceFunction&& other) noexcept { take(other); }

    InplaceFunction& operator=(InplaceFunction&& other) noexcept {
        if (this != &other) {
            reset();
            take(other);
        }
        return *this;
    }

    InplaceFunction(const InplaceFunction&) = delete;
    InplaceFunction& operator=(const InplaceFunction&) = delete;

    ~InplaceFunction() { reset(); }

    R operator()(Args... args) {
        if (!vtable_) throw std::bad_function_call{};
        return vtable_->invoke(buffer_, std::forward<Args>(args)...);
    }

    explicit operator bool() const noexcept { return vtable_ != nullptr; }

    void reset() noexcept {
        if (const VTable* v = std::exchange(vtable_, nullptr)) v->destroy(buffer_);
    }

private:
    // Precondition: *this is empty. Leaves `other` empty.
    void take(InplaceFunction& other) noexcept {
        if (!other.vtable_) return;
        for (std::size_t i = 0; i < Capacity; ++i) buffer_[i] = other.buffer_[i];  // BUG: not every type can be moved bytewise
        vtable_ = std::exchange(other.vtable_, nullptr);
    }

    alignas(std::max_align_t) std::byte buffer_[Capacity];
    const VTable* vtable_ = nullptr;
};
