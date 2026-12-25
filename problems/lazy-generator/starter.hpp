#pragma once
#include <coroutine>
#include <cstddef>
#include <exception>
#include <iterator>
#include <utility>

template <class T>
class Generator {
public:
    struct promise_type {
        // TODO: decide what each of these should do
        Generator get_return_object() { return Generator{}; }
        std::suspend_never initial_suspend() noexcept { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        std::suspend_never yield_value(const T&) noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() {}
    };

    class iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;

        const T& operator*() const { std::terminate(); }  // TODO
        iterator& operator++() { return *this; }          // TODO
        void operator++(int) { ++*this; }
        friend bool operator==(const iterator&, std::default_sentinel_t) { return true; }  // TODO
    };

    Generator(Generator&&) noexcept {}  // TODO
    Generator& operator=(Generator&&) noexcept { return *this; }  // TODO
    ~Generator() {}                     // TODO

    iterator begin() { return {}; }  // TODO
    std::default_sentinel_t end() const noexcept { return {}; }

private:
    Generator() = default;
};
