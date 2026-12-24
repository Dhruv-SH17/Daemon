#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>

class Semaphore {
public:
    explicit Semaphore(int permits) : permits_(permits) {}

    void acquire() {
        std::unique_lock lock(mutex_);
        available_.wait(lock, [&] { return permits_ > 0; });
        --permits_;
    }

    bool try_acquire() {
        std::lock_guard lock(mutex_);
        if (permits_ == 0) return false;
        --permits_;
        return true;
    }

    bool try_acquire_for(std::chrono::milliseconds t) {
        std::unique_lock lock(mutex_);
        if (!available_.wait_for(lock, t, [&] { return permits_ > 0; })) return false;
        --permits_;
        return true;
    }

    void release(int n = 1) {
        {
            std::lock_guard lock(mutex_);
            permits_ += n;
        }
        if (n == 1) available_.notify_one();
        else available_.notify_all();  // several threads may be able to continue
    }

private:
    std::mutex mutex_;  // guards permits_
    std::condition_variable available_;
    int permits_;
};
