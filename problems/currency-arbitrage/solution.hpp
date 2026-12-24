#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

struct Quote {
    int from;
    int to;
    double rate;  // one unit of `from` buys this many units of `to`
};

inline std::vector<int> find_arbitrage(int n, const std::vector<Quote>& quotes) {
    constexpr double kTolerance = 1e-9;  // smaller improvements are rounding
    struct Edge { std::size_t from, to; double weight; };
    std::vector<Edge> edges;
    edges.reserve(quotes.size());
    for (const Quote& q : quotes) edges.push_back({static_cast<std::size_t>(q.from), static_cast<std::size_t>(q.to), -std::log(q.rate)});

    const auto count = static_cast<std::size_t>(n);
    std::vector<double> dist(count, 0.0);  // as if a free edge led to every currency
    std::vector<std::size_t> parent(count, count);
    std::size_t improved = count;  // a currency that improved in the latest round, or count
    for (int round = 0; round < n; ++round) {
        improved = count;
        for (const Edge& e : edges) {
            if (dist[e.from] + e.weight < dist[e.to] - kTolerance) {
                dist[e.to] = dist[e.from] + e.weight;
                parent[e.to] = e.from;
                improved = e.to;
            }
        }
        if (improved == count) return {};  // settled, so there's no negative loop
    }

    // `improved` may only be downstream of the loop. n steps back is certain to be on it.
    std::size_t start = improved;
    for (int i = 0; i < n; ++i) start = parent[start];
    std::vector<int> loop;
    for (std::size_t c = start; loop.empty() || c != start; c = parent[c]) loop.push_back(static_cast<int>(c));
    std::reverse(loop.begin(), loop.end());  // the parents run backwards
    return loop;
}
