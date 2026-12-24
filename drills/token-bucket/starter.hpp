#pragma once
#include <cstdint>

class TokenBucket {
public:
    TokenBucket(std::int64_t rate, std::int64_t burst) {
        (void)rate, (void)burst;  // TODO
    }
    bool allow(std::int64_t now_ns, std::int64_t cost = 1) {
        (void)now_ns, (void)cost;  // TODO
        return true;
    }
};
