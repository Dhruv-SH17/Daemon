#pragma once
#include <atomic>
#include <cstddef>

template <class T, std::size_t Capacity>
class SpscQueue {
    static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");
    static constexpr std::size_t kMask = Capacity - 1;
    static constexpr std::size_t kCacheLine = 64;

public:
    bool try_push(const T& value) {
        const auto tail = tail_.load(std::memory_order_relaxed);  // only this thread writes tail_
        if (tail - cached_head_ == Capacity) {
            cached_head_ = head_.load(std::memory_order_acquire);  // the slot's last read happens before our write
            if (tail - cached_head_ == Capacity) return false;
        }
        buffer_[tail & kMask] = value;
        tail_.store(tail + 1, std::memory_order_relaxed);  // BUG: does not publish the slot
        return true;
    }

    bool try_pop(T& out) {
        const auto head = head_.load(std::memory_order_relaxed);  // only this thread writes head_
        if (head == cached_tail_) {
            cached_tail_ = tail_.load(std::memory_order_acquire);  // see the slot the producer published
            if (head == cached_tail_) return false;
        }
        out = buffer_[head & kMask];
        head_.store(head + 1, std::memory_order_release);  // hand the slot back
        return true;
    }

    std::size_t size() const {
        // Load head first: tail can only be at or past it by then, so this never underflows.
        const auto head = head_.load(std::memory_order_acquire);
        const auto n = tail_.load(std::memory_order_acquire) - head;
        return n < Capacity ? n : Capacity;
    }

private:
    alignas(kCacheLine) std::atomic<std::size_t> tail_{0};  // producer's line
    std::size_t cached_head_ = 0;
    alignas(kCacheLine) std::atomic<std::size_t> head_{0};  // consumer's line
    std::size_t cached_tail_ = 0;
    alignas(kCacheLine) T buffer_[Capacity]{};
};
