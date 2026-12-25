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

inline auto large_notionals(std::span<const Trade> trades, std::string_view symbol, int min_size, int n) {
    return trades
         | std::views::filter([&](const Trade& t) { return t.size >= min_size && t.symbol == symbol; })
         | std::views::transform([](const Trade& t) { return t.price * t.size; })
         | std::views::take(n);
}
