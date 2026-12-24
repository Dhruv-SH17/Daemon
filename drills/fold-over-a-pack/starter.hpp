#pragma once
#include <type_traits>
#include <utility>

template <class... Ts>
auto sum_of(const Ts&... xs) {
    ((void)xs, ...);  // TODO
    return 0;
}

template <class T, class... Ts>
bool is_one_of(const T& x, const Ts&... candidates) {
    (void)x, ((void)candidates, ...);  // TODO
    return false;
}

template <class T, class... Ts>
auto min_of(const T& first, const Ts&... rest) {
    ((void)rest, ...);  // TODO
    return first;
}

template <class C, class... Ts>
void push_all(C& container, Ts&&... xs) {
    (void)container, ((void)xs, ...);  // TODO
}
