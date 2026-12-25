#pragma once
#include <ranges>
#include <span>
#include <string>
#include <string_view>

struct Trade {
    std::string symbol;
    long price;
    int size;
};

// The notional of the first n trades in `symbol` with a size of at least min_size, as a view.
inline auto large_notionals(std::span<const Trade> trades, std::string_view symbol, int min_size, int n) {
    (void)trades, (void)symbol, (void)min_size, (void)n;
    return std::views::empty<long>;  // TODO
}
