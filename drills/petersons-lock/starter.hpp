#pragma once
#include <atomic>
#include <thread>

class PetersonLock {
public:
    void lock(int me) {
        (void)me;  // TODO
    }

    void unlock(int me) {
        (void)me;  // TODO
    }

private:
    std::atomic<bool> wants_[2] = {false, false};
    std::atomic<int> turn_{0};
};
