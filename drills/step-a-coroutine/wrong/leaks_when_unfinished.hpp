#pragma once
#include <coroutine>
#include <exception>
#include <utility>

class Stepper {
public:
    struct promise_type {
        std::exception_ptr error;

        Stepper get_return_object() { return Stepper(std::coroutine_handle<promise_type>::from_promise(*this)); }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { error = std::current_exception(); }
    };

    Stepper(Stepper&& other) noexcept : frame_(std::exchange(other.frame_, nullptr)) {}
    ~Stepper() {
        if (frame_ && frame_.done()) frame_.destroy();
    }

    bool step() {
        if (!frame_ || frame_.done()) return false;
        frame_.resume();
        if (auto error = std::exchange(frame_.promise().error, nullptr)) std::rethrow_exception(error);
        return !frame_.done();
    }

private:
    explicit Stepper(std::coroutine_handle<promise_type> frame) : frame_(frame) {}

    std::coroutine_handle<promise_type> frame_;
};
