#pragma once
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <utility>

class RecentTrades {
public:
    explicit RecentTrades(std::int64_t window) : window_(window) {}

    void add(std::int64_t time, std::int64_t price, std::int64_t quantity) {
        expire(time);  // so that the queue can't grow without calls to vwap
        trades_.push_back({time, price, quantity});
        value_ += price * quantity;
        quantity_ += quantity;
        high_.add(time, price);
        low_.add(time, price);
    }

    std::optional<double> vwap(std::int64_t now) {
        expire(now);
        if (trades_.empty()) return std::nullopt;
        return static_cast<double>(value_) / static_cast<double>(quantity_);
    }

    std::optional<std::int64_t> high(std::int64_t now) {
        expire(now);
        return high_.best();
    }

    std::optional<std::int64_t> low(std::int64_t now) {
        expire(now);
        return low_.best();
    }

private:
    // Only the trades that could still become the best one. Each is better than all those after it.
    template <class Better>
    class Candidates {
    public:
        void add(std::int64_t time, std::int64_t price) {
            if (!queue_.empty() && Better{}(queue_.back().second, price)) return;
            queue_.clear();
            queue_.emplace_back(time, price);
        }
        void expire(std::int64_t now, std::int64_t window) {
            while (!queue_.empty() && now - queue_.front().first >= window) queue_.pop_front();
        }
        std::optional<std::int64_t> best() const {
            if (queue_.empty()) return std::nullopt;
            return queue_.front().second;
        }

    private:
        std::deque<std::pair<std::int64_t, std::int64_t>> queue_;  // time and price
    };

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
        high_.expire(now, window_);
        low_.expire(now, window_);
    }

    std::int64_t window_;
    std::deque<Trade> trades_;  // oldest first
    std::int64_t value_ = 0;    // the sum of price * quantity
    std::int64_t quantity_ = 0;
    Candidates<std::greater<>> high_;
    Candidates<std::less<>> low_;
};
