#pragma once
#include <cstdint>
#include <vector>

inline std::int64_t cheapest(const std::vector<std::vector<std::int64_t>>& cost) {
    std::int64_t total = 0;
    std::vector<bool> used(cost.size());
    for (const auto& row : cost) {
        std::size_t pick = cost.size();
        for (std::size_t v = 0; v < row.size(); ++v)
            if (!used[v] && (pick == cost.size() || row[v] < row[pick])) pick = v;
        used[pick] = true;
        total += row[pick];
    }
    return total;
}
