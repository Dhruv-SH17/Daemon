#pragma once
#include <condition_variable>
#include <mutex>
#include <utility>

class TurnTaker {
public:
    explicit TurnTaker(int n) : n_(n) {}

    // Waits for this thread's turn, calls f(), then passes the turn on.
    template <class F>
    void take_turn(int id, F&& f) {
        {
            std::unique_lock lock(mutex_);
            changed_.wait(lock, [&] { return turn_ == id; });
            std::forward<F>(f)();
            turn_ = (turn_ + 1) % n_;
        }
        changed_.notify_all();  // the next thread could be any of the sleepers
    }

private:
    const int n_;
    std::mutex mutex_;  // guards turn_
    std::condition_variable changed_;
    int turn_ = 0;
};
