#pragma once
#include <functional>
#include <utility>

template <class F, class... Args>
decltype(auto) counted_call(long& calls, F&& f, Args&&... args) {
    ++calls;
    return std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
}
