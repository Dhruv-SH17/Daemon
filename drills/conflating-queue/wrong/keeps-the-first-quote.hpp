#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct Quote { std::int64_t bid = 0; std::int64_t ask = 0; };

class ConflatingQueue {
public:
    explicit ConflatingQueue(std::size_t symbols) : latest_(symbols), queued_(symbols, false), ring_(symbols) {}

    void publish(std::uint32_t symbol, Quote q) {
        if (queued_[symbol]) return;  // it keeps the place it already has
        latest_[symbol] = q;
        queued_[symbol] = true;
        ring_[(head_ + count_) % ring_.size()] = symbol;
        ++count_;
    }

    bool pop(std::uint32_t& symbol, Quote& q) {
        if (count_ == 0) return false;
        symbol = ring_[head_];
        q = latest_[symbol];
        queued_[symbol] = false;
        head_ = (head_ + 1) % ring_.size();
        --count_;
        return true;
    }

    std::size_t waiting() const { return count_; }

private:
    std::vector<Quote> latest_;        // by symbol
    std::vector<bool> queued_;         // by symbol
    std::vector<std::uint32_t> ring_;  // symbols, in the order they started waiting
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};
