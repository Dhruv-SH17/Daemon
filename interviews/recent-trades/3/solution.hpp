#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

class RecentTrades {
public:
    RecentTrades(std::int64_t window, std::int64_t buckets) : width_(window / buckets), ring_(static_cast<std::size_t>(buckets)) {}

    void add(std::int64_t time, std::int64_t price, std::int64_t quantity) {
        const std::int64_t number = time / width_;
        Bucket& b = ring_[static_cast<std::size_t>(number) % ring_.size()];
        if (b.number != number) b = Bucket{.number = number};  // it held an older bucket
        b.value += price * quantity;
        b.quantity += quantity;
        b.high = std::max(b.high, price);
        b.low = std::min(b.low, price);
    }

    std::optional<double> vwap(std::int64_t now) const {
        const Bucket t = total(now);
        if (t.quantity == 0) return std::nullopt;
        return static_cast<double>(t.value) / static_cast<double>(t.quantity);
    }

    std::optional<std::int64_t> high(std::int64_t now) const {
        const Bucket t = total(now);
        return t.quantity == 0 ? std::nullopt : std::optional(t.high);
    }

    std::optional<std::int64_t> low(std::int64_t now) const {
        const Bucket t = total(now);
        return t.quantity == 0 ? std::nullopt : std::optional(t.low);
    }

private:
    struct Bucket {
        std::int64_t number = -1;  // which bucket this is, counting from time 0
        std::int64_t value = 0;    // the sum of price * quantity
        std::int64_t quantity = 0;
        std::int64_t high = std::numeric_limits<std::int64_t>::min();
        std::int64_t low = std::numeric_limits<std::int64_t>::max();
    };

    Bucket total(std::int64_t now) const {
        const std::int64_t oldest = now / width_ - static_cast<std::int64_t>(ring_.size()) + 1;
        Bucket t;
        for (const Bucket& b : ring_) {
            if (b.number < 0 || b.number < oldest) continue;  // never used, or too old
            t.value += b.value;
            t.quantity += b.quantity;
            t.high = std::max(t.high, b.high);
            t.low = std::min(t.low, b.low);
        }
        return t;
    }

    std::int64_t width_;
    std::vector<Bucket> ring_;  // bucket n is at n % size
};
