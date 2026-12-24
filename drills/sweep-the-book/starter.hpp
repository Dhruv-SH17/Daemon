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
    (void)side; (void)levels; (void)qty; (void)limit;  // TODO
    return {};
}

inline double slippage_bps(Side side, double mid, const Sweep& s) {
    (void)side; (void)mid; (void)s;  // TODO
    return 0;
}
