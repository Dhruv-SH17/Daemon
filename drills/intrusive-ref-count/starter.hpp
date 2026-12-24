#pragma once
#include <atomic>
#include <utility>

class RefCounted {
public:
    void add_ref() const noexcept {
        // TODO
    }
    bool drop_ref() const noexcept {
        return false;  // TODO
    }
    long ref_count() const noexcept {
        return 0;  // TODO
    }
};

template <class T>
class IntrusivePtr {
public:
    IntrusivePtr() noexcept = default;
    explicit IntrusivePtr(T* p) noexcept : p_(p) {
        // TODO
    }

    // TODO: copy, move, assign, destroy

    T* get() const noexcept { return p_; }
    T& operator*() const noexcept { return *p_; }
    T* operator->() const noexcept { return p_; }
    explicit operator bool() const noexcept { return p_ != nullptr; }

private:
    T* p_ = nullptr;
};
