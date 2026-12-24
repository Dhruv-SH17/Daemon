#pragma once
#include <functional>
#include <utility>

// TODO: this copies every argument, and drops references from the result.
template <class F, class... Args>
auto counted_call(long& calls, F f, Args... args) {
    (void)calls;
    return f(args...);
}
