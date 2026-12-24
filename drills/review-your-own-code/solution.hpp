#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

struct Trade { std::int64_t time; std::int64_t price; std::int64_t quantity; };
struct Bar { std::int64_t start, open, high, low, close, volume; };

inline std::vector<Bar> make_bars(const std::vector<Trade>& trades, std::int64_t width) {
    std::vector<Bar> bars;
    for (const Trade& t : trades) {
        const std::int64_t start = t.time / width * width;
        if (bars.empty() || bars.back().start != start) bars.push_back({start, t.price, t.price, t.price, t.price, 0});
        Bar& b = bars.back();
        b.high = std::max(b.high, t.price);
        b.low = std::min(b.low, t.price);
        b.close = t.price;
        b.volume += t.quantity;
    }
    return bars;
}
