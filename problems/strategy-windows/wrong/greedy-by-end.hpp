#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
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
    const std::size_t n = windows.size();
    std::vector<std::size_t> order(n);  // indices, by end time
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return windows[a].end < windows[b].end; });

    std::vector<std::int64_t> best(n + 1, 0);  // best[i]: highest profit from the first i in order
    std::vector<std::size_t> before(n);        // how many of them end early enough for window i to follow
    for (std::size_t i = 0; i < n; ++i) {
        const Window& w = windows[order[i]];
        const auto fits = [&](std::size_t j) { return windows[j].end + gap <= w.start; };
        before[i] = static_cast<std::size_t>(std::partition_point(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(i), fits) - order.begin());
        best[i + 1] = best[before[i]] == best[i] ? best[i] + w.profit : best[i];  // BUG: takes whatever ends first
    }

    Plan plan{best[n], {}};
    for (std::size_t i = n; i > 0;) {
        if (best[i] == best[i - 1]) {
            --i;  // window i - 1 isn't needed
        } else {
            plan.chosen.push_back(order[i - 1]);
            i = before[i - 1];
        }
    }
    std::reverse(plan.chosen.begin(), plan.chosen.end());
    return plan;
}
