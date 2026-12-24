#pragma once
#include <condition_variable>
#include <mutex>

class Barrier {
public:
    explicit Barrier(int n) : n_(n) {}

    // Returns true for exactly one thread in each round.
    bool arrive_and_wait() {
        std::unique_lock lock(mutex_);
        if (++arrived_ == n_) {
            arrived_ = 0;
            ++round_;
            released_.notify_all();
            return true;
        }
        const unsigned mine = round_;
        released_.wait(lock, [&] { return round_ != mine; });  // stays true, however late this thread wakes
        return false;
    }

private:
    const int n_;
    std::mutex mutex_;  // guards the fields below
    std::condition_variable released_;
    int arrived_ = 0;
    unsigned round_ = 0;
};
