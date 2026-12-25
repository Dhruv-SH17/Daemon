#pragma once
#include <coroutine>
#include <cstddef>
#include <deque>
#include <exception>
#include <limits>

struct Job {
    struct promise_type {
        Job get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
    };
    std::coroutine_handle<promise_type> handle;
};

class Scheduler {
public:
    Scheduler() = default;
    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;
    ~Scheduler() {}  // TODO

    void spawn(Job job) {
        job.handle.destroy();  // TODO: keep it instead
    }

    void run() { run(std::numeric_limits<std::size_t>::max()); }

    std::size_t run(std::size_t turns) {
        (void)turns;
        return 0;  // TODO
    }
};
