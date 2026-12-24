#pragma once
#include <cstdlib>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

template <class Signature>
class FunctionRef;

template <class R, class... Args>
class FunctionRef<R(Args...)> {
public:
    template <class F>
    FunctionRef(F&& f) noexcept {
        (void)f;  // TODO
    }

    R operator()(Args... args) const {
        ((void)args, ...);  // TODO
        std::abort();
    }

private:
    // TODO: two pointers
};
