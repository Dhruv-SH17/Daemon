#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

struct Trade { std::int64_t time; std::int64_t price; std::int64_t quantity; };
struct Bar { std::int64_t start, open, high, low, close, volume; };

inline std::vector<Bar> make_bars(const std::vector<Trade>& trades, std::int64_t width) {
    std::vector<Bar> bars;
    if (trades.empty()) return bars;
    auto fresh = [&](const Trade& t) { return Bar{t.time / width * width, t.price, t.price, t.price, t.price, 0}; };
    Bar current = fresh(trades[0]);
    for (const Trade& t : trades) {
        if (t.time >= current.start + width) {
            bars.push_back(current);
            current = fresh(t);
        }
        current.high = std::max(current.high, t.price);
        current.low = std::min(current.low, t.price);
        current.close = t.price;
        current.volume += t.quantity;
    }
    return bars;
}
