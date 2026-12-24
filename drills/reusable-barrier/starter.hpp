#pragma once
#include <condition_variable>
#include <mutex>

class Barrier {
public:
    explicit Barrier(int n) {
        (void)n;  // TODO
    }

    // Returns true for exactly one thread in each round.
    bool arrive_and_wait() {
        return false;  // TODO
    }
};
