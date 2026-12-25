#pragma once
#include <coroutine>
#include <cstdint>
#include <exception>
#include <list>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

template <class T = void>
class Task {
public:
    // TODO: store the result, the exception and whoever is waiting.
    // Task<void> needs return_void instead of return_value.
    struct promise_type;

    Task(Task&&) noexcept {}
    ~Task() {}

    auto operator co_await() && {
        struct Awaiter {
            bool await_ready() { return true; }
            void await_suspend(std::coroutine_handle<>) {}
            T await_resume() { std::terminate(); }  // TODO
        };
        return Awaiter{};
    }

private:
    Task() = default;
};

template <class T>
struct Task<T>::promise_type {
    Task get_return_object() { return Task{}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_value(T) {}
    void unhandled_exception() {}
};
template <>
struct Task<void>::promise_type {
    Task get_return_object() { return Task{}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
};

class EventLoop {
public:
    EventLoop() = default;
    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    std::int64_t now() const { return 0; }  // TODO

    auto sleep(std::int64_t ms) {
        (void)ms;
        return std::suspend_never{};  // TODO
    }

    void spawn(Task<void> task) { (void)task; }  // TODO

    void run() {}  // TODO
};
