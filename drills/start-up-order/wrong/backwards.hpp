#pragma once
#include <cstddef>
#include <vector>

struct Dependency { int before, after; };

inline std::vector<int> start_order(int n, const std::vector<Dependency>& deps) {
    const auto count = static_cast<std::size_t>(n);
    std::vector<std::vector<int>> next(count);
    std::vector<int> waiting_for(count, 0);
    for (const auto& [before, after] : deps) {
        next[static_cast<std::size_t>(after)].push_back(before);
        ++waiting_for[static_cast<std::size_t>(before)];
    }
    std::vector<int> order;  // also serves as the queue
    order.reserve(count);
    for (int s = 0; s < n; ++s)
        if (waiting_for[static_cast<std::size_t>(s)] == 0) order.push_back(s);
    for (std::size_t i = 0; i < order.size(); ++i)
        for (const int s : next[static_cast<std::size_t>(order[i])])
            if (--waiting_for[static_cast<std::size_t>(s)] == 0) order.push_back(s);
    if (order.size() != count) return {};  // the rest are in a cycle, or behind one
    return order;
}
