#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <queue>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

class Candles {
public:
    bool light(std::uint64_t id, std::int64_t seconds) {
        if (!burning_.insert(id).second) return false;
        candles_.push({burned_ + seconds, next_++, id});
        return true;
    }

    std::vector<std::uint64_t> advance(std::int64_t seconds) {
        const std::int64_t before = burned_;
        burned_ += seconds * rate_;
        std::vector<Candle> gone;
        while (!candles_.empty() && candles_.top().out_at <= burned_) {
            gone.push_back(candles_.top());
            burning_.erase(candles_.top().id);
            candles_.pop();
        }
        const auto second = [&](const Candle& c) { return (c.out_at - before + rate_ - 1) / rate_; };
        std::ranges::sort(gone, [&](const Candle& a, const Candle& b) {
            return std::pair(second(a), a.sequence) < std::pair(second(b), b.sequence);
        });
        std::vector<std::uint64_t> out;
        for (const Candle& c : gone) out.push_back(c.id);
        return out;
    }

    void draught(std::int64_t rate) { rate_ = rate; }

    std::optional<std::int64_t> next_out() const {
        if (candles_.empty() || rate_ == 0) return std::nullopt;
        const std::int64_t left = candles_.top().out_at - burned_;
        return (left + rate_ - 1) / rate_;  // rounded up
    }

    std::size_t burning() const { return burning_.size(); }

private:
    struct Candle {
        std::int64_t out_at;     // what burned_ will be when it goes out
        std::uint64_t sequence;  // the order it was lit in
        std::uint64_t id;
        bool operator>(const Candle& other) const { return std::tie(out_at, sequence) > std::tie(other.out_at, other.sequence); }
    };
    std::priority_queue<Candle, std::vector<Candle>, std::greater<>> candles_;  // the next to go out is on top
    std::unordered_set<std::uint64_t> burning_;
    std::int64_t burned_ = 0;  // the wax that a candle lit at the start would have lost, in seconds of normal air
    std::int64_t rate_ = 1;
    std::uint64_t next_ = 0;
};
