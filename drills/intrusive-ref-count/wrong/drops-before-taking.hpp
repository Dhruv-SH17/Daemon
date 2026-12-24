#pragma once
#include <atomic>
#include <utility>

class RefCounted {
public:
    RefCounted() noexcept = default;
    RefCounted(const RefCounted&) = delete;
    RefCounted& operator=(const RefCounted&) = delete;

    // Relaxed: the caller already has a reference, and nothing is published by taking another.
    void add_ref() const noexcept { refs_.fetch_add(1, std::memory_order_relaxed); }

    // Release: my writes to the object come before the delete. Acquire: the deleter sees everyone's writes.
    bool drop_ref() const noexcept { return refs_.fetch_sub(1, std::memory_order_acq_rel) == 1; }

    long ref_count() const noexcept { return refs_.load(std::memory_order_relaxed); }

protected:
    ~RefCounted() = default;  // stops anyone deleting through a RefCounted*

private:
    mutable std::atomic<long> refs_{0};
};

template <class T>
class IntrusivePtr {
public:
    IntrusivePtr() noexcept = default;
    explicit IntrusivePtr(T* p) noexcept : p_(p) {
        if (p_) p_->add_ref();
    }
    IntrusivePtr(const IntrusivePtr& other) noexcept : IntrusivePtr(other.p_) {}
    IntrusivePtr(IntrusivePtr&& other) noexcept : p_(std::exchange(other.p_, nullptr)) {}

    IntrusivePtr& operator=(const IntrusivePtr& other) noexcept {
        if (p_ && p_->drop_ref()) delete p_;
        p_ = other.p_;
        if (p_) p_->add_ref();
        return *this;
    }

    ~IntrusivePtr() {
        if (p_ && p_->drop_ref()) delete p_;
    }

    T* get() const noexcept { return p_; }
    T& operator*() const noexcept { return *p_; }
    T* operator->() const noexcept { return p_; }
    explicit operator bool() const noexcept { return p_ != nullptr; }

private:
    T* p_ = nullptr;
};
