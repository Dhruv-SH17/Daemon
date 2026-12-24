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
    std::vector<Bar> bars;
    std::int64_t value = 0;  // price * quantity over the bar that's open now, kept exact
    for (const Trade& t : trades) {
        const std::int64_t base = trades[0].t_ns;
        const std::int64_t start = base + (t.t_ns - base) / interval_ns * interval_ns;
        if (bars.empty() || bars.back().start_ns != start) {
            bars.push_back({start, t.price, t.price, t.price, t.price, 0, 0});
            value = 0;
        }
        Bar& b = bars.back();
        b.high = std::max(b.high, t.price);
        b.low = std::min(b.low, t.price);
        b.close = t.price;
        b.volume += t.qty;
        value += t.price * static_cast<std::int64_t>(t.qty);
        b.vwap = static_cast<double>(value) / static_cast<double>(b.volume);
    }
    return bars;
}
