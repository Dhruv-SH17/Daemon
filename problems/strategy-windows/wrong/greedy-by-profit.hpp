#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numeric>
#include <vector>

struct Window {
    std::int64_t start;
    std::int64_t end;
    std::int64_t profit;
};

struct Plan {
    std::int64_t profit;
    std::vector<std::size_t> chosen;  // indices into the input, in time order
};

inline Plan best_plan(const std::vector<Window>& windows, std::int64_t gap) {
    std::vector<std::size_t> order(windows.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return windows[a].profit > windows[b].profit; });
    std::map<std::int64_t, std::size_t> taken;  // by start
    Plan plan{0, {}};
    for (const std::size_t i : order) {
        const auto next = taken.lower_bound(windows[i].start);
        if (next != taken.end() && windows[next->second].start < windows[i].end + gap) continue;
        if (next != taken.begin() && windows[i].start < windows[std::prev(next)->second].end + gap) continue;
        taken[windows[i].start] = i;
        plan.profit += windows[i].profit;
    }
    for (const auto& [start, i] : taken) plan.chosen.push_back(i);
    return plan;
}
