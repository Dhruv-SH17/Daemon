#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>

class RecentTrades {
public:
    explicit RecentTrades(std::int64_t window) : window_(window) {}

    void add(std::int64_t time, std::int64_t price, std::int64_t quantity) {
        expire(time);  // so that the queue can't grow without calls to vwap
        trades_.push_back({time, price, quantity});
        value_ += price * quantity;
        quantity_ += quantity;
    }

    std::optional<double> vwap(std::int64_t now) {
        expire(now);
        if (trades_.empty()) return std::nullopt;
        return static_cast<double>(value_) / static_cast<double>(quantity_);
    }

    std::optional<std::int64_t> high(std::int64_t now) {
        expire(now);
        if (trades_.empty()) return std::nullopt;
        return std::ranges::max(trades_, {}, &Trade::price).price;
    }

    std::optional<std::int64_t> low(std::int64_t now) {
        expire(now);
        if (trades_.empty()) return std::nullopt;
        return std::ranges::min(trades_, {}, &Trade::price).price;
    }

private:
    struct Trade {
        std::int64_t time;
        std::int64_t price;
        std::int64_t quantity;
    };

    void expire(std::int64_t now) {
        while (!trades_.empty() && now - trades_.front().time >= window_) {
            const Trade& t = trades_.front();
            value_ -= t.price * t.quantity;
            quantity_ -= t.quantity;
            trades_.pop_front();
        }
    }

    std::int64_t window_;
    std::deque<Trade> trades_;  // oldest first
    std::int64_t value_ = 0;    // the sum of price * quantity
    std::int64_t quantity_ = 0;
};
