#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>

class Event {
public:
    void set() {
        {
            // With the lock held, this can't fall between a waiter's check and its sleep.
            std::lock_guard lock(mutex_);
            set_ = true;
        }
        changed_.notify_all();
    }

    // Returns true once the event is set, or false if it isn't set within t.
    bool wait_for(std::chrono::milliseconds t) {
        std::unique_lock lock(mutex_);
        return changed_.wait_for(lock, t, [&] { return set_; });
    }

private:
    std::mutex mutex_;  // guards set_
    std::condition_variable changed_;
    bool set_ = false;
};
