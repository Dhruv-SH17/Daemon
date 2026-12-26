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

    std::vector<std::uint64_t> tick() {
        std::vector<std::uint64_t> out;
        for (Candle& c : candles_) {
            if (--c.left == 0) out.push_back(c.id);
        }
        std::erase_if(candles_, [](const Candle& c) { return c.left == 0; });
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
