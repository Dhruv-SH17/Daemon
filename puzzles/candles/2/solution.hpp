#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <queue>
#include <tuple>
#include <unordered_set>
#include <vector>

class Candles {
public:
    bool light(std::uint64_t id, std::int64_t seconds) {
        if (!burning_.insert(id).second) return false;
        candles_.push({now_ + seconds, next_++, id});
        return true;
    }

    std::vector<std::uint64_t> advance(std::int64_t seconds) {
        now_ += seconds;
        std::vector<std::uint64_t> out;
        while (!candles_.empty() && candles_.top().out_at <= now_) {
            out.push_back(candles_.top().id);
            burning_.erase(candles_.top().id);
            candles_.pop();
        }
        return out;
    }

    std::size_t burning() const { return burning_.size(); }

private:
    struct Candle {
        std::int64_t out_at;     // what the clock says when it goes out
        std::uint64_t sequence;  // the order it was lit in
        std::uint64_t id;
        bool operator>(const Candle& other) const { return std::tie(out_at, sequence) > std::tie(other.out_at, other.sequence); }
    };
    std::priority_queue<Candle, std::vector<Candle>, std::greater<>> candles_;  // the next to go out is on top
    std::unordered_set<std::uint64_t> burning_;
    std::int64_t now_ = 0;
    std::uint64_t next_ = 0;
};
