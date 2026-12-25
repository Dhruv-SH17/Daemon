#pragma once
#include <coroutine>

class Event {
public:
    Event() = default;
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

    bool is_set() const noexcept { return false; }  // TODO

    void set() {
        // TODO
    }

    // TODO: return an awaiter that waits for the event
    auto operator co_await() noexcept { return std::suspend_never{}; }
};
