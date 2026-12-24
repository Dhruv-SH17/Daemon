#pragma once
#include <algorithm>
#include <cstdint>

class TokenBucket {
public:
    TokenBucket(std::int64_t rate, std::int64_t burst)
        : rate_(rate), capacity_(burst * kUnitsPerToken), units_(capacity_) {}

    bool allow(std::int64_t now_ns, std::int64_t cost = 1) {
        if (last_ < 0) last_ = now_ns;
        if (now_ns > last_) {
            const std::int64_t elapsed = now_ns - last_;
            const std::int64_t missing = capacity_ - units_;
            // Compare before multiplying, because elapsed * rate_ could overflow.
            if (elapsed > missing / rate_) units_ = capacity_;
            else units_ += elapsed * rate_;
            last_ = now_ns;
        }
        if (cost > units_ / kUnitsPerToken) return false;
        units_ -= cost * kUnitsPerToken;
        return true;
    }

private:
    // rate_ tokens a second is exactly rate_ units a nanosecond, so nothing is ever rounded.
    static constexpr std::int64_t kUnitsPerToken = 1'000'000'000;

    std::int64_t rate_;
    std::int64_t capacity_;
    std::int64_t units_;
    std::int64_t last_ = -1;  // no call yet
};
