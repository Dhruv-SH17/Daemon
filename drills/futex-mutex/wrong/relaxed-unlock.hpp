#pragma once
#include <atomic>
#include <cstdint>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

class FutexLock {
public:
    void lock() {
        std::uint32_t expected = kFree;
        if (state_.compare_exchange_strong(expected, kLocked, std::memory_order_acquire, std::memory_order_relaxed)) return;
        // From here on, take the lock as contended: other threads may be asleep too.
        while (state_.exchange(kContended, std::memory_order_acquire) != kFree) {
            // Sleeps only if the state is still kContended, so an unlock in between isn't missed.
            futex(FUTEX_WAIT_PRIVATE, kContended);
        }
    }

    bool try_lock() {
        std::uint32_t expected = kFree;
        return state_.compare_exchange_strong(expected, kLocked, std::memory_order_acquire, std::memory_order_relaxed);
    }

    void unlock() {
        if (state_.exchange(kFree, std::memory_order_relaxed) == kContended) futex(FUTEX_WAKE_PRIVATE, 1);
    }

private:
    static constexpr std::uint32_t kFree = 0, kLocked = 1, kContended = 2;

    void futex(int op, std::uint32_t value) {
        ::syscall(SYS_futex, reinterpret_cast<std::uint32_t*>(&state_), op, value, nullptr, nullptr, 0);
    }

    std::atomic<std::uint32_t> state_{kFree};
    static_assert(sizeof(std::atomic<std::uint32_t>) == 4);  // a futex is always 32 bits
};
