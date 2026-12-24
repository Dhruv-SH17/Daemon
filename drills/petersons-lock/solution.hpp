#pragma once
#include <atomic>
#include <thread>

class PetersonLock {
public:
    void lock(int me) {
        const int other = 1 - me;
        // All seq_cst: this thread's stores must be visible before it reads the other's flag.
        wants_[me].store(true, std::memory_order_seq_cst);
        turn_.store(other, std::memory_order_seq_cst);
        while (wants_[other].load(std::memory_order_seq_cst) && turn_.load(std::memory_order_seq_cst) == other)
            std::this_thread::yield();
    }

    void unlock(int me) { wants_[me].store(false, std::memory_order_release); }

private:
    std::atomic<bool> wants_[2] = {false, false};
    std::atomic<int> turn_{0};
};
