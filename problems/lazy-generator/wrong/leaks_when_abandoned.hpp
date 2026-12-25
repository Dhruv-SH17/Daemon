#pragma once
#include <coroutine>
#include <cstddef>
#include <exception>
#include <iterator>
#include <memory>
#include <utility>

template <class T>
class Generator {
public:
    struct promise_type {
        const T* value = nullptr;  // the object in the paused co_yield expression
        std::exception_ptr error;

        Generator get_return_object() { return Generator(Handle::from_promise(*this)); }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(const T& v) noexcept {
            value = std::addressof(v);
            return {};
        }
        void return_void() {}
        void unhandled_exception() { error = std::current_exception(); }
        void await_transform() = delete;  // a generator only yields

        void rethrow() {
            if (error) std::rethrow_exception(std::exchange(error, nullptr));
        }
    };

    class iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;

        const T& operator*() const { return *frame_.promise().value; }
        iterator& operator++() {
            frame_.resume();
            frame_.promise().rethrow();
            return *this;
        }
        void operator++(int) { ++*this; }
        friend bool operator==(const iterator& it, std::default_sentinel_t) { return it.frame_.done(); }

    private:
        friend Generator;
        explicit iterator(std::coroutine_handle<promise_type> frame) : frame_(frame) {}
        std::coroutine_handle<promise_type> frame_;
    };

    Generator(Generator&& other) noexcept : frame_(std::exchange(other.frame_, nullptr)) {}
    Generator& operator=(Generator&& other) noexcept {
        std::swap(frame_, other.frame_);  // `other` frees the old frame when it's destroyed
        return *this;
    }
    ~Generator() {
        if (frame_ && frame_.done()) frame_.destroy();
    }

    iterator begin() {
        frame_.resume();
        frame_.promise().rethrow();
        return iterator(frame_);
    }
    std::default_sentinel_t end() const noexcept { return {}; }

private:
    using Handle = std::coroutine_handle<promise_type>;
    explicit Generator(Handle frame) : frame_(frame) {}

    Handle frame_;
};
