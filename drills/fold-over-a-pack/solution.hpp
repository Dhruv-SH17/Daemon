#pragma once
#include <type_traits>
#include <utility>

template <class... Ts>
auto sum_of(const Ts&... xs) {
    return (xs + ... + 0);
}

template <class T, class... Ts>
bool is_one_of(const T& x, const Ts&... candidates) {
    return ((x == candidates) || ...);  // an empty || fold is false
}

template <class T, class... Ts>
auto min_of(const T& first, const Ts&... rest) {
    std::common_type_t<T, Ts...> best = first;
    ((best = rest < best ? rest : best), ...);
    return best;
}

template <class C, class... Ts>
void push_all(C& container, Ts&&... xs) {
    (container.push_back(std::forward<Ts>(xs)), ...);
}
