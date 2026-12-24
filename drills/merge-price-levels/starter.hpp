#pragma once
#include <cstdint>
#include <vector>

struct Level {
    std::int64_t price;
    std::int64_t qty;
    bool operator==(const Level&) const = default;
};

inline std::vector<Level> merge_bids(const std::vector<Level>& a, const std::vector<Level>& b) {
    (void)a, (void)b;  // TODO
    return {};
}
