#pragma once
#include <coroutine>
#include <exception>
#include <utility>

class Stepper {
public:
    struct promise_type {
        // TODO: decide what each of these should do
        Stepper get_return_object() { return Stepper{}; }
        std::suspend_never initial_suspend() noexcept { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() {}
    };

    Stepper(Stepper&&) noexcept {}
    ~Stepper() {}  // TODO

    bool step() { return false; }  // TODO

private:
    Stepper() = default;
};
