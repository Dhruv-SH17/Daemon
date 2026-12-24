#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct Level { std::int64_t price; std::uint32_t qty; };

inline double imbalance(std::span<const Level> bids, std::span<const Level> asks, std::size_t depth) {
    const auto total = [depth](std::span<const Level> side) {
        std::uint64_t sum = 0;
        for (const Level& l : side.first(std::min(depth, side.size()))) sum += l.qty;
        return sum;
    };
    const auto b = total(bids), a = total(asks);
    return b + a == 0 ? 0 : static_cast<double>(b - a) / static_cast<double>(b + a);
}

inline std::optional<double> microprice(Level best_bid, Level best_ask) {
    const double b = best_bid.qty, a = best_ask.qty;
    if (b + a == 0) return std::nullopt;
    // Each price is weighted by the other side's quantity.
    return (static_cast<double>(best_bid.price) * a + static_cast<double>(best_ask.price) * b) / (b + a);
}
