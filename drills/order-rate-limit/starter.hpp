#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class RateLimiter {
public:
    RateLimiter(std::size_t max_orders, std::int64_t window_ns) {
        (void)max_orders; (void)window_ns;  // TODO
    }

    bool allow(std::int64_t now_ns) {
        (void)now_ns;  // TODO
        return true;
    }
};
