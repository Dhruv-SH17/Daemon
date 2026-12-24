#pragma once
#include <condition_variable>
#include <mutex>

class CountdownLatch {
public:
    explicit CountdownLatch(int count) : count_(count) {}

    void count_down() {
        std::lock_guard lock(mutex_);
        // Notified under the lock, so a waiter can't return and destroy the latch before notify_all is done.
        if (--count_ == 0) opened_.notify_one();
    }

    void wait() {
        std::unique_lock lock(mutex_);
        opened_.wait(lock, [&] { return count_ == 0; });
    }

    void arrive_and_wait() {
        count_down();
        wait();
    }

private:
    std::mutex mutex_;  // guards count_
    std::condition_variable opened_;
    int count_;
};
