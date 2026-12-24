#pragma once
#include <cstddef>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

template <class F, class Tuple>
decltype(auto) apply_tuple(F&& f, Tuple&& t) {
    // TODO: this only works for a tuple of two, and never moves
    if constexpr (std::tuple_size_v<std::remove_reference_t<Tuple>> == 2)
        return f(std::get<0>(t), std::get<1>(t));
}

template <class Tuple, class F>
void for_each_in(Tuple&& t, F&& f) {
    (void)t, (void)f;  // TODO
}
