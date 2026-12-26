#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <queue>
#include <tuple>
#include <unordered_set>
#include <vector>

class Candles {
public:
    bool light(std::uint64_t id, std::int64_t seconds) {
        if (!burning_.insert(id).second) return false;
        candles_.push({now_ + in_seconds(seconds), next_++, id});
        return true;
    }

    std::vector<std::uint64_t> advance(std::int64_t seconds) {
        if (rate_) now_ += seconds;
        std::vector<std::uint64_t> out;
        while (rate_ && !candles_.empty() && candles_.top().out_at <= now_) {
            out.push_back(candles_.top().id);
            burning_.erase(candles_.top().id);
            candles_.pop();
        }
        return out;
    }

    void draught(std::int64_t rate) {
        std::vector<Candle> all;
        for (; !candles_.empty(); candles_.pop()) all.push_back(candles_.top());
        const std::int64_t old = rate_;
        rate_ = rate;
        for (Candle& c : all) {
            c.out_at = now_ + in_seconds((c.out_at - now_) * (old ? old : 1));
            candles_.push(c);
        }
    }

    std::optional<std::int64_t> next_out() const {
        if (candles_.empty() || rate_ == 0) return std::nullopt;
        return candles_.top().out_at - now_;
    }

    std::size_t burning() const { return burning_.size(); }

private:
    std::int64_t in_seconds(std::int64_t wax) const { return rate_ ? (wax + rate_ - 1) / rate_ : wax; }

    struct Candle {
        std::int64_t out_at;     // what the clock will say when it goes out
        std::uint64_t sequence;  // the order it was lit in
        std::uint64_t id;
        bool operator>(const Candle& other) const { return std::tie(out_at, sequence) > std::tie(other.out_at, other.sequence); }
    };
    std::priority_queue<Candle, std::vector<Candle>, std::greater<>> candles_;  // the next to go out is on top
    std::unordered_set<std::uint64_t> burning_;
    std::int64_t now_ = 0;
    std::int64_t rate_ = 1;
    std::uint64_t next_ = 0;
};
