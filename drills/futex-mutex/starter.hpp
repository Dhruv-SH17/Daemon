#pragma once
#include <atomic>
#include <cstdint>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

class FutexLock {
public:
    void lock() {
        // TODO
    }
    bool try_lock() {
        return true;  // TODO
    }
    void unlock() {
        // TODO
    }

private:
    std::atomic<std::uint32_t> state_{0};
    static_assert(sizeof(std::atomic<std::uint32_t>) == 4);  // a futex is always 32 bits
};
