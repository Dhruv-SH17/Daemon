#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>

class Semaphore {
public:
    explicit Semaphore(int permits) {
        (void)permits;  // TODO
    }

    void acquire() {
        // TODO
    }

    bool try_acquire() {
        return false;  // TODO
    }

    bool try_acquire_for(std::chrono::milliseconds t) {
        (void)t;  // TODO
        return false;
    }

    void release(int n = 1) {
        (void)n;  // TODO
    }
};
