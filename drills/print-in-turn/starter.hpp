#pragma once
#include <condition_variable>
#include <mutex>
#include <utility>

class TurnTaker {
public:
    explicit TurnTaker(int n) {
        (void)n;  // TODO
    }

    // Waits for this thread's turn, calls f(), then passes the turn on.
    template <class F>
    void take_turn(int id, F&& f) {
        (void)id;  // TODO
        std::forward<F>(f)();
    }
};
