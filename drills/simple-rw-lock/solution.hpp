#pragma once
#include <condition_variable>
#include <mutex>

class RwLock {
public:
    void lock() {
        std::unique_lock guard(mutex_);
        changed_.wait(guard, [&] { return !writer_ && readers_ == 0; });
        writer_ = true;
    }

    void unlock() {
        {
            std::lock_guard guard(mutex_);
            writer_ = false;
        }
        changed_.notify_all();  // every waiting reader can go in
    }

    void lock_shared() {
        std::unique_lock guard(mutex_);
        changed_.wait(guard, [&] { return !writer_; });
        ++readers_;
    }

    void unlock_shared() {
        bool last;
        {
            std::lock_guard guard(mutex_);
            last = --readers_ == 0;
        }
        if (last) changed_.notify_all();  // only writers can be waiting now
    }

private:
    std::mutex mutex_;  // guards the two fields below, and is held only briefly
    std::condition_variable changed_;
    int readers_ = 0;
    bool writer_ = false;
};
