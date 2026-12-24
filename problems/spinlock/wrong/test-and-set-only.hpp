#pragma once
#include <atomic>
#include <immintrin.h>

class Spinlock {
public:
    Spinlock() = default;
    Spinlock(const Spinlock&) = delete;
    Spinlock& operator=(const Spinlock&) = delete;

    void lock() noexcept {
        while (locked_.exchange(true, std::memory_order_acquire)) {
            _mm_pause();  // BUG: every retry is a write, so the cache line bounces between waiters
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
