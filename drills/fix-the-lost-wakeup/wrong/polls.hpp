#pragma once
#include <atomic>
#include <chrono>
#include <thread>

class Event {
public:
    void set() { set_ = true; }

    bool wait_for(std::chrono::milliseconds t) {
        const auto end = std::chrono::steady_clock::now() + t;
        while (!set_ && std::chrono::steady_clock::now() < end) std::this_thread::yield();
        return set_;
    }

private:
    std::atomic<bool> set_{false};
};
