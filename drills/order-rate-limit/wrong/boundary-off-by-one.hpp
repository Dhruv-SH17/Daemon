#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class RateLimiter {
public:
    RateLimiter(std::size_t max_orders, std::int64_t window_ns) : sent_(max_orders), window_(window_ns) {}

    bool allow(std::int64_t now_ns) {
        // sent_[next_] is the order sent max_orders ago, once the ring has filled up.
        if (count_ == sent_.size() && now_ns - sent_[next_] <= window_) return false;
        sent_[next_] = now_ns;
        next_ = next_ + 1 == sent_.size() ? 0 : next_ + 1;
        if (count_ < sent_.size()) ++count_;
        return true;
    }

private:
    std::vector<std::int64_t> sent_;  // times of the last max_orders orders
    std::int64_t window_;
    std::size_t next_ = 0;
    std::size_t count_ = 0;
};
