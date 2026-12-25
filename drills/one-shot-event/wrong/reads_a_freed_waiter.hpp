#pragma once
#include <coroutine>
#include <utility>

class Event {
    struct Awaiter {
        Event& event;
        std::coroutine_handle<> waiting = nullptr;
        Awaiter* next = nullptr;

        bool await_ready() const noexcept { return event.set_; }
        void await_suspend(std::coroutine_handle<> h) noexcept {
            waiting = h;
            *event.last_ = this;
            event.last_ = &next;
        }
        void await_resume() const noexcept {}
    };

public:
    Event() = default;
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

    bool is_set() const noexcept { return set_; }

    void set() {
        if (std::exchange(set_, true)) return;
        for (Awaiter* a = first_; a; a = a->next) a->waiting.resume();
    }

    Awaiter operator co_await() noexcept { return Awaiter{*this}; }

private:
    bool set_ = false;
    Awaiter* first_ = nullptr;
    Awaiter** last_ = &first_;  // the pointer that the next waiter goes in
};
