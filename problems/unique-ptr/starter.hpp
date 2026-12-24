#pragma once
#include <concepts>
#include <cstddef>
#include <utility>

// Provided.
template <class T>
struct DefaultDelete {
    DefaultDelete() noexcept = default;
    template <class U>
        requires std::convertible_to<U*, T*>
    DefaultDelete(const DefaultDelete<U>&) noexcept {}

    void operator()(T* p) const noexcept {
        static_assert(sizeof(T) > 0, "T must be complete here");
        delete p;
    }
};

template <class T, class Deleter = DefaultDelete<T>>
class UniquePtr {
public:
    UniquePtr() noexcept {}
    UniquePtr(std::nullptr_t) noexcept {}

    explicit UniquePtr(T* p) noexcept {
        // TODO
        (void)p;
    }

    UniquePtr(T* p, Deleter deleter) noexcept {
        // TODO
        (void)p;
        (void)deleter;
    }

    ~UniquePtr() {
        // TODO
    }

    UniquePtr(UniquePtr&& other) noexcept {
        // TODO
        (void)other;
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    // TODO: constrain this, so that it only accepts compatible types.
    template <class U, class E>
    UniquePtr(UniquePtr<U, E>&& other) noexcept {
        // TODO
        (void)other;
    }

    T* get() const noexcept {
        // TODO
        return nullptr;
    }
    T& operator*() const noexcept { return *get(); }
    T* operator->() const noexcept { return get(); }
    explicit operator bool() const noexcept { return get() != nullptr; }

    Deleter& get_deleter() noexcept { return deleter_; }
    const Deleter& get_deleter() const noexcept { return deleter_; }

    // Gives up ownership and returns the pointer.
    T* release() noexcept {
        // TODO
        return nullptr;
    }

    // Owns p, and deletes the old object.
    void reset(T* p = nullptr) noexcept {
        // TODO
        (void)p;
    }

    void swap(UniquePtr& other) noexcept {
        // TODO
        (void)other;
    }

private:
    // TODO: the pointer, and a deleter that takes no space when it's empty
    Deleter deleter_{};
};
