#pragma once
#include <cstdint>
#include <vector>

struct Link {
    int from;
    int to;
    std::int64_t latency;
};

inline std::vector<std::int64_t> fastest_from(int n, const std::vector<Link>& links, int source) {
    std::vector<std::vector<Link>> out(static_cast<std::size_t>(n));
    for (const Link& l : links) out[static_cast<std::size_t>(l.from)].push_back(l);
    std::vector<std::int64_t> dist(static_cast<std::size_t>(n), -1);
    std::vector<bool> done(static_cast<std::size_t>(n));
    dist[static_cast<std::size_t>(source)] = 0;
    for (;;) {
        int v = -1;
        for (int i = 0; i < n; ++i) {
            const auto u = static_cast<std::size_t>(i);
            if (!done[u] && dist[u] >= 0 && (v < 0 || dist[u] < dist[static_cast<std::size_t>(v)])) v = i;
        }
        if (v < 0) return dist;
        done[static_cast<std::size_t>(v)] = true;
        for (const Link& l : out[static_cast<std::size_t>(v)]) {
            auto& d = dist[static_cast<std::size_t>(l.to)];
            const auto next = dist[static_cast<std::size_t>(v)] + l.latency;
            if (d < 0 || next < d) d = next;
        }
    }
}
