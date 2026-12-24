#pragma once
#include <cstddef>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

template <class F, class Tuple>
decltype(auto) apply_tuple(F&& f, Tuple&& t) {
    constexpr std::size_t n = std::tuple_size_v<std::remove_reference_t<Tuple>>;
    // The lambda exists only to turn the sequence into a pack, I...
    return [&]<std::size_t... I>(std::index_sequence<I...>) -> decltype(auto) {
        return std::invoke(std::forward<F>(f), std::get<I>(std::forward<Tuple>(t))...);
    }(std::make_index_sequence<n>{});
}

template <class Tuple, class F>
void for_each_in(Tuple&& t, F&& f) {
    auto copy = std::forward<Tuple>(t);
    apply_tuple([&](auto&&... xs) { (f(std::forward<decltype(xs)>(xs)), ...); }, copy);
}
