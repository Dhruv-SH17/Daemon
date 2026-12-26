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
        for (std::size_t i = 0; i < candles_.size();) {
            if (--candles_[i].left > 0) {
                ++i;
                continue;
            }
            out.push_back(candles_[i].id);
            candles_[i] = candles_.back();
            candles_.pop_back();
        }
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
