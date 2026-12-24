#pragma once
#include <atomic>
#include <type_traits>
#include <utility>

template <class T>
class WeakPtr;

template <class T>
class SharedPtr {
public:
    SharedPtr() noexcept = default;

    template <class Y>
        requires std::is_convertible_v<Y*, T*>
    explicit SharedPtr(Y* p) {
        // TODO
        (void)p;
    }

    template <class Y, class D>
        requires std::is_convertible_v<Y*, T*>
    SharedPtr(Y* p, D deleter) {
        // TODO
        (void)p;
        (void)deleter;
    }

    SharedPtr(const SharedPtr& other) noexcept {
        // TODO
        (void)other;
    }

    SharedPtr(SharedPtr&& other) noexcept {
        // TODO
        (void)other;
    }

    template <class Y>
        requires std::is_convertible_v<Y*, T*>
    SharedPtr(const SharedPtr<Y>& other) noexcept {
        // TODO
        (void)other;
    }

    template <class Y>
        requires std::is_convertible_v<Y*, T*>
    SharedPtr(SharedPtr<Y>&& other) noexcept {
        // TODO
        (void)other;
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    ~SharedPtr() {
        // TODO
    }

    void reset() noexcept {
        // TODO
    }

    T* get() const noexcept { return nullptr; }          // TODO
    long use_count() const noexcept { return 0; }        // TODO

    T& operator*() const noexcept { return *get(); }
    T* operator->() const noexcept { return get(); }
    explicit operator bool() const noexcept { return get() != nullptr; }

private:
    // TODO: at most 16 bytes
};

template <class T>
class WeakPtr {
public:
    WeakPtr() noexcept = default;

    WeakPtr(const SharedPtr<T>& shared) noexcept {
        // TODO
        (void)shared;
    }

    WeakPtr(const WeakPtr& other) noexcept {
        // TODO
        (void)other;
    }

    WeakPtr(WeakPtr&& other) noexcept {
        // TODO
        (void)other;
    }

    WeakPtr& operator=(const WeakPtr& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    WeakPtr& operator=(WeakPtr&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    ~WeakPtr() {
        // TODO
    }

    // Returns an owner, or an empty pointer if the object is gone.
    SharedPtr<T> lock() const noexcept {
        // TODO
        return {};
    }

    bool expired() const noexcept {
        // TODO
        return true;
    }

    void reset() noexcept {
        // TODO
    }
};

// One allocation for the object and its control block.
template <class T, class... Args>
SharedPtr<T> MakeShared(Args&&... args) {
    // TODO
    ((void)args, ...);
    return {};
}
