#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <queue>
#include <tuple>
#include <vector>

struct Link {
    int from;
    int to;
    std::int64_t latency;
    int fee;
};

struct Route {
    std::int64_t latency;
    int fee;
    bool operator==(const Route&) const = default;
};

inline std::optional<Route> best_route(int n, const std::vector<Link>& links, int source, int target, int budget) {
    std::vector<std::vector<Link>> out(static_cast<std::size_t>(n));
    for (const Link& l : links)
        if (l.fee >= 0) out[static_cast<std::size_t>(l.from)].push_back(l);

    using State = std::tuple<std::int64_t, int, int>;  // latency, fee, site: compared in that order
    std::priority_queue<State, std::vector<State>, std::greater<>> heap;
    // The lowest fee with which each site has left the heap. Everything that leaves later is at least as slow.
    std::vector<int> lowest_fee(static_cast<std::size_t>(n), budget + 1);
    heap.emplace(0, 0, source);
    while (!heap.empty()) {
        const auto [latency, fee, site] = heap.top();
        heap.pop();
        if (site == target) return fee <= budget ? std::optional(Route{latency, fee}) : std::nullopt;
        if (lowest_fee[static_cast<std::size_t>(site)] != budget + 1) continue;  // no faster and no cheaper than before
        lowest_fee[static_cast<std::size_t>(site)] = fee;
        for (const Link& l : out[static_cast<std::size_t>(site)])
            if (lowest_fee[static_cast<std::size_t>(l.to)] == budget + 1) heap.emplace(latency + l.latency, fee + l.fee, l.to);
    }
    return std::nullopt;
}
