#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>

class Event {
public:
    void set() {
        set_ = true;
        changed_.notify_all();
    }

    bool wait_for(std::chrono::milliseconds t) {
        std::unique_lock lock(mutex_);
        return changed_.wait_for(lock, t, [&] { return set_.load(); });
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::atomic<bool> set_{false};
};
