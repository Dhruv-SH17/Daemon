#pragma once
#include <concepts>
#include <cstddef>
#include <type_traits>
#include <utility>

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
    static_assert(!std::is_array_v<T>, "arrays are not supported");

public:
    UniquePtr() noexcept = default;
    UniquePtr(std::nullptr_t) noexcept {}
    explicit UniquePtr(T* p) noexcept : ptr_(p) {}
    UniquePtr(T* p, Deleter deleter) noexcept : ptr_(p), deleter_(std::move(deleter)) {}
    ~UniquePtr() { reset(); }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept
        : ptr_(other.release()), deleter_(std::move(other.deleter_)) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset(other.release());  // the old object goes to the old deleter
            deleter_ = std::move(other.deleter_);
        }
        return *this;
    }

    template <class U, class E>
        requires std::convertible_to<U*, T*> && std::convertible_to<E, Deleter>
    UniquePtr(UniquePtr<U, E>&& other) noexcept
        : ptr_(other.release()), deleter_(std::move(other.get_deleter())) {}

    T* get() const noexcept { return ptr_; }
    T& operator*() const noexcept { return *ptr_; }
    T* operator->() const noexcept { return ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }
    Deleter& get_deleter() noexcept { return deleter_; }
    const Deleter& get_deleter() const noexcept { return deleter_; }

    T* release() noexcept { return std::exchange(ptr_, nullptr); }

    void reset(T* p = nullptr) noexcept {
        T* old = std::exchange(ptr_, p);  // update first: the deleter may look at this object
        if (old) deleter_(old);
    }

    void swap(UniquePtr& other) noexcept {
        using std::swap;
        swap(ptr_, other.ptr_);
        swap(deleter_, other.deleter_);
    }

private:
    T* ptr_ = nullptr;
    [[no_unique_address]] Deleter deleter_{};
};
