#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

enum class Side { buy, sell };

class TickArrayBook {
public:
    TickArrayBook(std::int64_t min_price, std::size_t levels)
        : min_price_(min_price), levels_(static_cast<std::int64_t>(levels)), bids_(levels), asks_(levels), best_ask_(levels_) {}

    bool add(Side side, std::int64_t price, std::uint64_t qty) {
        if (!in_range(price) || qty == 0) return false;
        const std::int64_t i = price - min_price_;
        if (side == Side::buy) {
            bids_[static_cast<std::size_t>(i)] += qty;
            best_bid_ = std::max(best_bid_, i);
        } else {
            asks_[static_cast<std::size_t>(i)] += qty;
            best_ask_ = std::min(best_ask_, i);
        }
        return true;
    }

    bool remove(Side side, std::int64_t price, std::uint64_t qty) {
        if (!in_range(price) || qty == 0) return false;
        const std::int64_t i = price - min_price_;
        auto& q = side == Side::buy ? bids_ : asks_;
        if (q[static_cast<std::size_t>(i)] < qty) return false;
        q[static_cast<std::size_t>(i)] -= qty;
        // Only emptying the best level can change the best price.
        if (side == Side::buy) {
            while (best_bid_ >= 0 && bids_[static_cast<std::size_t>(best_bid_)] == 0) --best_bid_;
        } else {
            while (best_ask_ < levels_ && asks_[static_cast<std::size_t>(best_ask_)] == 0) ++best_ask_;
        }
        return true;
    }

    std::optional<std::int64_t> best(Side side) const {
        const std::int64_t i = side == Side::buy ? best_bid_ : best_ask_;
        if (i < 0 || i >= levels_) return std::nullopt;
        return min_price_ + i;
    }

    std::uint64_t qty_at(Side side, std::int64_t price) const {
        if (!in_range(price)) return 0;
        return (side == Side::buy ? bids_ : asks_)[static_cast<std::size_t>(price - min_price_)];
    }

private:
    bool in_range(std::int64_t price) const { return price >= min_price_ && price - min_price_ <= levels_; }

    std::int64_t min_price_;
    std::int64_t levels_;
    std::vector<std::uint64_t> bids_, asks_;
    std::int64_t best_bid_ = -1;  // an index, or -1 if there are no bids
    std::int64_t best_ask_;       // an index, or levels_ if there are no asks
};
