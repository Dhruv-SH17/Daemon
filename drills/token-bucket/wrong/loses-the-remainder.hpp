#pragma once
#include <algorithm>
#include <cstdint>

class TokenBucket {
public:
    TokenBucket(std::int64_t rate, std::int64_t burst) : rate_(rate), burst_(burst), tokens_(burst) {}

    bool allow(std::int64_t now_ns, std::int64_t cost = 1) {
        if (last_ < 0) last_ = now_ns;
        if (now_ns > last_) {
            const auto arrived = static_cast<__int128>(now_ns - last_) * rate_ / 1'000'000'000;
            tokens_ = static_cast<std::int64_t>(std::min<__int128>(burst_, tokens_ + arrived));
            last_ = now_ns;
        }
        if (tokens_ < cost) return false;
        tokens_ -= cost;
        return true;
    }

private:
    std::int64_t rate_, burst_, tokens_, last_ = -1;
};
