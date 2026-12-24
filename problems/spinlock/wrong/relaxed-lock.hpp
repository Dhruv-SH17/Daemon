#pragma once
#include <atomic>
#include <immintrin.h>

class Spinlock {
public:
    Spinlock() = default;
    Spinlock(const Spinlock&) = delete;
    Spinlock& operator=(const Spinlock&) = delete;

    void lock() noexcept {
        while (locked_.exchange(true, std::memory_order_relaxed)) {  // BUG: doesn't see the last holder's writes
            // Wait with plain loads, so every waiter can share the cache line until the holder writes to it.
            while (locked_.load(std::memory_order_relaxed)) _mm_pause();
        }
    }

    bool try_lock() noexcept {
        // The load avoids taking the cache line exclusively when the attempt is bound to fail.
        return !locked_.load(std::memory_order_relaxed) && !locked_.exchange(true, std::memory_order_acquire);
    }

    void unlock() noexcept { locked_.store(false, std::memory_order_release); }

private:
    std::atomic<bool> locked_{false};
};
