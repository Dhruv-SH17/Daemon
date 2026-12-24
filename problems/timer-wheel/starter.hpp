#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

class TimerWheel {
public:
    using Callback = std::function<void()>;
    using TimerId = std::uint64_t;

    explicit TimerWheel(std::uint64_t start = 0) {
        // TODO
        (void)start;
    }

    // Schedules cb for now() + delay. A delay of 0 counts as 1.
    TimerId schedule(std::uint64_t delay, Callback cb) {
        // TODO
        (void)delay;
        (void)cb;
        return 0;
    }

    // Returns true if the timer was pending. It then never fires.
    bool cancel(TimerId id) {
        // TODO
        (void)id;
        return false;
    }

    // Fires every timer due at or before target, in order, and moves now() to target.
    // Returns the number fired.
    std::size_t advance(std::uint64_t target) {
        // TODO
        (void)target;
        return 0;
    }

    std::uint64_t now() const {
        // TODO
        return 0;
    }

    // Number of pending timers.
    std::size_t size() const {
        // TODO
        return 0;
    }

private:
    // TODO: levels, slots and timer storage
};
