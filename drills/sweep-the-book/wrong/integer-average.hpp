#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>

enum class Side { buy, sell };
struct Level { std::int64_t price; std::uint32_t qty; };  // price in ticks

struct Sweep {
    std::uint64_t filled = 0;  // units traded
    std::int64_t value = 0;    // sum of price * quantity over the trades, in ticks
    std::int64_t worst = 0;    // price of the last trade, or 0 if nothing traded
};

inline Sweep sweep(Side side, std::span<const Level> levels, std::uint64_t qty, std::optional<std::int64_t> limit) {
    Sweep s;
    for (const Level& l : levels) {
        if (s.filled == qty) break;
        if (limit && (side == Side::buy ? l.price > *limit : l.price < *limit)) break;
        const std::uint64_t take = std::min<std::uint64_t>(l.qty, qty - s.filled);
        if (take == 0) continue;
        s.filled += take;
        s.value += l.price * static_cast<std::int64_t>(take);
        s.worst = l.price;
    }
    return s;
}

inline double slippage_bps(Side side, double mid, const Sweep& s) {
    const double average = static_cast<double>(s.value / static_cast<std::int64_t>(s.filled));
    const double worse_by = side == Side::buy ? average - mid : mid - average;
    return worse_by / mid * 10'000;
}
