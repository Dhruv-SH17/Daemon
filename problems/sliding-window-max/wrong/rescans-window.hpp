#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>
#include <stdexcept>

// BUG: correct, but every query is O(n).
class RollingHighLow {
public:
    explicit RollingHighLow(std::int64_t window) : window_(window) {
        if (window <= 0) throw std::invalid_argument("window must be positive");
    }
    void add(std::int64_t ts, std::int64_t price) {
        advance(ts);
        trades_.push_back({ts, price});
    }
    void advance(std::int64_t now) {
        if (now < now_) throw std::invalid_argument("time went backwards");
        now_ = now;
        while (!trades_.empty() && now_ - trades_.front().ts >= window_) trades_.pop_front();
    }
    std::optional<std::int64_t> high() const {
        std::optional<std::int64_t> best;
        for (const auto& t : trades_) best = best ? std::max(*best, t.price) : t.price;
        return best;
    }
    std::optional<std::int64_t> low() const {
        std::optional<std::int64_t> best;
        for (const auto& t : trades_) best = best ? std::min(*best, t.price) : t.price;
        return best;
    }

private:
    struct Trade { std::int64_t ts, price; };
    std::int64_t window_, now_ = 0;
    std::deque<Trade> trades_;
};
