#pragma once
#include <atomic>
#include <thread>

class PetersonLock {
public:
    void lock(int me) {
        const int other = 1 - me;
        wants_[me].store(true, std::memory_order_release);
        turn_.store(other, std::memory_order_release);
        while (wants_[other].load(std::memory_order_acquire) && turn_.load(std::memory_order_acquire) == other)
            std::this_thread::yield();
    }

    void unlock(int me) { wants_[me].store(false, std::memory_order_release); }

private:
    std::atomic<bool> wants_[2] = {false, false};
    std::atomic<int> turn_{0};
};
