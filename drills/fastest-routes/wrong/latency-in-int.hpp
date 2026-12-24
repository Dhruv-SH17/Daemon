#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

struct Link {
    int from;
    int to;
    std::int64_t latency;
};

inline std::vector<std::int64_t> fastest_from(int n, const std::vector<Link>& links, int source) {
    using Entry = std::pair<std::int64_t, std::size_t>;  // latency so far, then venue
    std::vector<std::vector<Entry>> out(static_cast<std::size_t>(n));
    for (const Link& l : links) out[static_cast<std::size_t>(l.from)].emplace_back(l.latency, static_cast<std::size_t>(l.to));

    std::vector<std::int64_t> dist(static_cast<std::size_t>(n), -1);
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> heap;
    dist[static_cast<std::size_t>(source)] = 0;
    heap.emplace(0, static_cast<std::size_t>(source));
    while (!heap.empty()) {
        const auto [d, v] = heap.top();
        heap.pop();
        if (d != dist[v]) continue;  // stale: a faster route was found after this was pushed
        for (const auto& [latency, to] : out[v]) {
            const int next = static_cast<int>(d + latency);
            if (dist[to] == -1 || next < dist[to]) {
                dist[to] = next;
                heap.emplace(next, to);
            }
        }
    }
    return dist;
}
