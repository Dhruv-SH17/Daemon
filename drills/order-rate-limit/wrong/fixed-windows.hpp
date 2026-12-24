#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class RateLimiter {
public:
    RateLimiter(std::size_t max_orders, std::int64_t window_ns) : sent_(max_orders), window_(window_ns) {}

    bool allow(std::int64_t now_ns) {
        // sent_[next_] is the order sent max_orders ago, once the ring has filled up.
        if (now_ns / window_ != static_cast<std::int64_t>(next_)) {
            next_ = static_cast<std::size_t>(now_ns / window_);
            count_ = 0;
        }
        if (count_ == sent_.size()) return false;
        ++count_;
        return true;
    }

private:
    std::vector<std::int64_t> sent_;  // times of the last max_orders orders
    std::int64_t window_;
    std::size_t next_ = 0;
    std::size_t count_ = 0;
};
