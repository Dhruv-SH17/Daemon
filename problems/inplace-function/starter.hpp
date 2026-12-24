#pragma once
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

template <class Signature, std::size_t Capacity = 48>
class InplaceFunction;

template <class R, class... Args, std::size_t Capacity>
class InplaceFunction<R(Args...), Capacity> {
public:
    InplaceFunction() noexcept = default;

    // TODO: constrain this constructor
    template <class F>
    InplaceFunction(F&& f) {
        // TODO
        (void)f;
    }

    InplaceFunction(InplaceFunction&& other) noexcept {
        // TODO
        (void)other;
    }

    InplaceFunction& operator=(InplaceFunction&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    InplaceFunction(const InplaceFunction&) = delete;
    InplaceFunction& operator=(const InplaceFunction&) = delete;

    ~InplaceFunction() {
        // TODO
    }

    R operator()(Args... args) {
        // TODO
        ((void)args, ...);
        throw std::bad_function_call{};
    }

    explicit operator bool() const noexcept {
        // TODO
        return false;
    }

    void reset() noexcept {
        // TODO
    }

private:
    // TODO: a buffer and one pointer
};
