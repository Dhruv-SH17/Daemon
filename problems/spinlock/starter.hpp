#pragma once
#include <atomic>
#include <immintrin.h>  // _mm_pause

class Spinlock {
public:
    Spinlock() = default;
    Spinlock(const Spinlock&) = delete;
    Spinlock& operator=(const Spinlock&) = delete;

    // Returns once the calling thread holds the lock.
    void lock() noexcept {
        // TODO
    }

    // Makes one attempt. Returns true if the calling thread now holds the lock.
    bool try_lock() noexcept {
        // TODO
        return false;
    }

    // Called only by the thread that holds the lock.
    void unlock() noexcept {
        // TODO
    }

private:
    // TODO: at most 8 bytes of state
};
