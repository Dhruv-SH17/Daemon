#pragma once
#include <vector>

struct Dependency { int before, after; };

inline std::vector<int> start_order(int n, const std::vector<Dependency>& deps) {
    std::vector<int> order;
    std::vector<bool> started(static_cast<std::size_t>(n));
    while (static_cast<int>(order.size()) < n) {
        std::vector<bool> blocked(static_cast<std::size_t>(n));
        for (const auto& d : deps)
            if (!started[static_cast<std::size_t>(d.before)]) blocked[static_cast<std::size_t>(d.after)] = true;
        const auto before = order.size();
        for (int s = 0; s < n; ++s)
            if (!started[static_cast<std::size_t>(s)] && !blocked[static_cast<std::size_t>(s)]) order.push_back(s);
        for (auto i = before; i < order.size(); ++i) started[static_cast<std::size_t>(order[i])] = true;
        if (order.size() == before) return {};
    }
    return order;
}
