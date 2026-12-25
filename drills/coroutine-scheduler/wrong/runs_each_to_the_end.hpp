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
    ~Scheduler() {
        for (auto job : ready_) job.destroy();
    }

    void spawn(Job job) { ready_.push_back(job.handle); }

    void run() { run(std::numeric_limits<std::size_t>::max()); }

    std::size_t run(std::size_t turns) {
        std::size_t taken = 0;
        while (taken < turns && !ready_.empty()) {
            auto job = ready_.front();
            ready_.pop_front();
            while (!job.done() && taken < turns) {
                job.resume();
                ++taken;
            }
            if (job.done()) job.destroy();
            else ready_.push_front(job);
        }
        return taken;
    }

private:
    std::deque<std::coroutine_handle<>> ready_;
};
