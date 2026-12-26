#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

class Candles {
public:
    bool light(std::uint64_t id, std::int64_t seconds) {
        if (std::ranges::find(candles_, id, &Candle::id) != candles_.end()) return false;
        candles_.push_back({id, seconds});
        return true;
    }

    std::vector<std::uint64_t> advance(std::int64_t seconds) {
        std::vector<Candle> gone;
        for (Candle& c : candles_) c.left -= seconds;
        std::erase_if(candles_, [&](const Candle& c) {
            if (c.left > 0) return false;
            gone.push_back(c);
            return true;
        });
        std::ranges::stable_sort(gone, {}, &Candle::left);  // the furthest below zero went out first
        std::vector<std::uint64_t> out;
        for (const Candle& c : gone) out.push_back(c.id);
        return out;
    }

    std::size_t burning() const { return candles_.size(); }

private:
    struct Candle {
        std::uint64_t id;
        std::int64_t left;  // seconds
    };
    std::vector<Candle> candles_;  // in the order they were lit
};
