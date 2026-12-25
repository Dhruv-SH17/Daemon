#pragma once
#include <iterator>
#include <ranges>
#include <utility>

template <std::ranges::view V>
    requires std::ranges::forward_range<V>
class EveryNth : public std::ranges::view_interface<EveryNth<V>> {
public:
    EveryNth(V base, std::ranges::range_difference_t<V> n) : base_(std::move(base)), n_(n) {}

    // TODO: return your own iterator, which moves n items at a time
    auto begin() { return std::ranges::begin(base_); }
    auto end() { return std::ranges::end(base_); }

private:
    V base_;
    std::ranges::range_difference_t<V> n_;
};

// Lets EveryNth(some_vector, 3) work, by wrapping the vector in a view.
template <class R>
EveryNth(R&&, std::ranges::range_difference_t<R>) -> EveryNth<std::views::all_t<R>>;
