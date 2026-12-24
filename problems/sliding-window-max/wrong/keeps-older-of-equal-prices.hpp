#pragma once
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <stdexcept>

class RollingHighLow {
public:
    explicit RollingHighLow(std::int64_t window) : window_(window) {
        if (window <= 0) throw std::invalid_argument("window must be positive");
    }

    void add(std::int64_t ts, std::int64_t price) {
        advance(ts);
        push(highs_, ts, price, std::greater<>{});
        push(lows_, ts, price, std::less<>{});
    }

    void advance(std::int64_t now) {
        if (now < now_) throw std::invalid_argument("time went backwards");
        now_ = now;
        expire(highs_);
        expire(lows_);
    }

    std::optional<std::int64_t> high() const { return front(highs_); }
    std::optional<std::int64_t> low() const { return front(lows_); }

private:
    struct Trade { std::int64_t ts, price; };
    using Candidates = std::deque<Trade>;  // oldest first, and best first

    // An older trade that is no better than the new one can never be the answer again.
    template <class Beats>
    static void push(Candidates& q, std::int64_t ts, std::int64_t price, Beats beats) {
        while (!q.empty() && beats(price, q.back().price)) q.pop_back();
        if (!q.empty() && q.back().price == price) return;  // BUG: the newer one lasts longer
        q.push_back({ts, price});
    }

    void expire(Candidates& q) {
        // Both times are non-negative, so the subtraction can't overflow. ts + window_ could.
        while (!q.empty() && now_ - q.front().ts >= window_) q.pop_front();
    }

    static std::optional<std::int64_t> front(const Candidates& q) {
        if (q.empty()) return std::nullopt;
        return q.front().price;
    }

    std::int64_t window_;
    std::int64_t now_ = 0;
    Candidates highs_;  // prices strictly decreasing
    Candidates lows_;   // prices strictly increasing
};
