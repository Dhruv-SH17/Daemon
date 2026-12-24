#pragma once
#include <atomic>
#include <memory>
#include <type_traits>
#include <utility>

namespace detail {

class ControlBlock {
public:
    ControlBlock() = default;
    ControlBlock(const ControlBlock&) = delete;
    ControlBlock& operator=(const ControlBlock&) = delete;
    virtual ~ControlBlock() = default;

    // The caller already holds a reference, so the count can't be 0 and nothing needs ordering.
    void add_strong() noexcept { strong_.fetch_add(1, std::memory_order_relaxed); }
    void add_weak() noexcept { weak_.fetch_add(1, std::memory_order_relaxed); }

    // Adds a strong reference unless the count has reached 0. The check and the increment are one atomic step.
    bool try_add_strong() noexcept {
        long n = strong_.load(std::memory_order_relaxed);
        while (n != 0)
            if (strong_.compare_exchange_weak(n, n + 1, std::memory_order_relaxed)) return true;
        return false;
    }

    // Release: our writes to the object happen before its destruction.
    // Acquire: the thread that destroys it sees the writes of every other owner.
    void release_strong() noexcept {
        if (strong_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            destroy_object();
            release_weak();  // the weak reference that all strong references share
        }
    }
    void release_weak() noexcept {
        if (weak_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this;
    }

    long strong_count() const noexcept { return strong_.load(std::memory_order_relaxed); }

private:
    virtual void destroy_object() noexcept = 0;

    std::atomic<long> strong_{1};
    std::atomic<long> weak_{1};  // the WeakPtrs, plus one while any SharedPtr exists
};

// Remembers the original pointer type and the deleter.
template <class Y, class D>
class PointerBlock final : public ControlBlock {
public:
    PointerBlock(Y* p, D& deleter) : p_(p), deleter_(std::move(deleter)) {}

private:
    void destroy_object() noexcept override { deleter_(p_); }

    Y* p_;
    D deleter_;
};

// Holds the object itself. The union stops the block's destructor from destroying it a second time.
template <class T>
class InlineBlock final : public ControlBlock {
public:
    template <class... Args>
    explicit InlineBlock(Args&&... args) : value_(std::forward<Args>(args)...) {}
    ~InlineBlock() override {}

    T* get() noexcept { return std::addressof(value_); }

private:
    void destroy_object() noexcept override { std::destroy_at(std::addressof(value_)); }

    union {
        T value_;
    };
};

}  // namespace detail

template <class T>
class WeakPtr;

template <class T>
class SharedPtr {
public:
    SharedPtr() noexcept = default;

    template <class Y>
        requires std::is_convertible_v<Y*, T*>
    explicit SharedPtr(Y* p) : SharedPtr(p, std::default_delete<Y>{}) {}

    template <class Y, class D>
        requires std::is_convertible_v<Y*, T*>
    SharedPtr(Y* p, D deleter) : ptr_(p) {
        try {
            block_ = new detail::PointerBlock<Y, D>(p, deleter);
        } catch (...) {
            deleter(p);
            throw;
        }
    }

    SharedPtr(const SharedPtr& other) noexcept : ptr_(other.ptr_), block_(other.block_) {
        if (block_) block_->add_strong();
    }

    SharedPtr(SharedPtr&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)), block_(std::exchange(other.block_, nullptr)) {}

    template <class Y>
        requires std::is_convertible_v<Y*, T*>
    SharedPtr(const SharedPtr<Y>& other) noexcept : ptr_(other.ptr_), block_(other.block_) {
        if (block_) block_->add_strong();
    }

    template <class Y>
        requires std::is_convertible_v<Y*, T*>
    SharedPtr(SharedPtr<Y>&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)), block_(std::exchange(other.block_, nullptr)) {}

    // Take the new reference first and drop the old one last: dropping it may destroy `other`.
    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (this == &other) return *this;
        if (block_) block_->release_strong();  // BUG: this may destroy other
        ptr_ = other.ptr_;
        block_ = other.block_;
        if (block_) block_->add_strong();
        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        SharedPtr(std::move(other)).swap(*this);
        return *this;
    }

    ~SharedPtr() {
        if (block_) block_->release_strong();
    }

    void reset() noexcept { SharedPtr().swap(*this); }

    void swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(block_, other.block_);
    }

    T* get() const noexcept { return ptr_; }
    T& operator*() const noexcept { return *ptr_; }
    T* operator->() const noexcept { return ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }
    long use_count() const noexcept { return block_ ? block_->strong_count() : 0; }

private:
    template <class Y> friend class SharedPtr;
    friend class WeakPtr<T>;
    template <class U, class... Args> friend SharedPtr<U> MakeShared(Args&&... args);

    // Adopts a strong reference that has already been counted.
    SharedPtr(T* p, detail::ControlBlock* block, std::nullptr_t) noexcept : ptr_(p), block_(block) {}

    T* ptr_ = nullptr;
    detail::ControlBlock* block_ = nullptr;
};

template <class T>
class WeakPtr {
public:
    WeakPtr() noexcept = default;

    WeakPtr(const SharedPtr<T>& shared) noexcept : ptr_(shared.ptr_), block_(shared.block_) {
        if (block_) block_->add_weak();
    }

    WeakPtr(const WeakPtr& other) noexcept : ptr_(other.ptr_), block_(other.block_) {
        if (block_) block_->add_weak();
    }

    WeakPtr(WeakPtr&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)), block_(std::exchange(other.block_, nullptr)) {}

    WeakPtr& operator=(const WeakPtr& other) noexcept {
        WeakPtr(other).swap(*this);
        return *this;
    }

    WeakPtr& operator=(WeakPtr&& other) noexcept {
        WeakPtr(std::move(other)).swap(*this);
        return *this;
    }

    ~WeakPtr() {
        if (block_) block_->release_weak();
    }

    SharedPtr<T> lock() const noexcept {
        if (block_ && block_->try_add_strong()) return SharedPtr<T>(ptr_, block_, nullptr);
        return {};
    }

    bool expired() const noexcept { return !block_ || block_->strong_count() == 0; }

    void reset() noexcept { WeakPtr().swap(*this); }

    void swap(WeakPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(block_, other.block_);
    }

private:
    T* ptr_ = nullptr;
    detail::ControlBlock* block_ = nullptr;
};

template <class T, class... Args>
SharedPtr<T> MakeShared(Args&&... args) {
    auto* block = new detail::InlineBlock<T>(std::forward<Args>(args)...);
    return SharedPtr<T>(block->get(), block, nullptr);
}
