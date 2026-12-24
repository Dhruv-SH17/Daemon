#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct Level {
    std::int64_t price;
    std::int64_t qty;
    bool operator==(const Level&) const = default;
};

inline std::vector<Level> merge_bids(const std::vector<Level>& a, const std::vector<Level>& b) {
    std::vector<Level> out;
    out.reserve(a.size() + b.size());
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i].price > b[j].price) out.push_back(a[i++]);
        else if (a[i].price < b[j].price) out.push_back(b[j++]);
        else {
            out.push_back({a[i].price, a[i].qty + b[j].qty});
            ++i, ++j;
        }
    }
    while (i < a.size()) out.push_back(a[i++]);
    while (j < b.size()) out.push_back(b[j++]);
    return out;
}
