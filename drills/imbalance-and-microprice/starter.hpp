#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct Level { std::int64_t price; std::uint32_t qty; };

inline double imbalance(std::span<const Level> bids, std::span<const Level> asks, std::size_t depth) {
    (void)bids; (void)asks; (void)depth;  // TODO
    return 0;
}

inline std::optional<double> microprice(Level best_bid, Level best_ask) {
    (void)best_bid; (void)best_ask;  // TODO
    return std::nullopt;
}
