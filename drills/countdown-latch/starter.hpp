#pragma once
#include <condition_variable>
#include <mutex>

class CountdownLatch {
public:
    explicit CountdownLatch(int count) {
        (void)count;  // TODO
    }

    void count_down() {
        // TODO
    }

    void wait() {
        // TODO
    }

    void arrive_and_wait() {
        // TODO
    }
};
