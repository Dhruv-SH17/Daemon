#pragma once
#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

struct Trade { std::int64_t t_ns; std::int64_t price; std::uint32_t qty; };

struct Bar {
    std::int64_t start_ns;
    std::int64_t open, high, low, close;  // first, highest, lowest and last price
    std::uint64_t volume;                 // total quantity
    double vwap;                          // volume-weighted average price
};

inline std::vector<Bar> make_bars(std::span<const Trade> trades, std::int64_t interval_ns) {
    (void)trades; (void)interval_ns;  // TODO
    return {};
}
