#pragma once
#include <vector>

struct Quote {
    int from;
    int to;
    double rate;  // one unit of `from` buys this many units of `to`
};

struct Search {
    std::vector<std::vector<Quote>> out;
    std::vector<bool> used;
    std::vector<int> path;
    bool go(int at, double product) {
        for (const Quote& q : out[static_cast<std::size_t>(at)]) {
            if (q.to == path[0] && product * q.rate > 1 + 1e-9) return true;
            if (used[static_cast<std::size_t>(q.to)]) continue;
            used[static_cast<std::size_t>(q.to)] = true;
            path.push_back(q.to);
            if (go(q.to, product * q.rate)) return true;
            path.pop_back();
            used[static_cast<std::size_t>(q.to)] = false;
        }
        return false;
    }
};

inline std::vector<int> find_arbitrage(int n, const std::vector<Quote>& quotes) {
    Search s{std::vector<std::vector<Quote>>(static_cast<std::size_t>(n)), std::vector<bool>(static_cast<std::size_t>(n)), {}};
    for (const Quote& q : quotes) s.out[static_cast<std::size_t>(q.from)].push_back(q);
    for (int c = 0; c < n; ++c) {
        s.path = {c};
        s.used.assign(static_cast<std::size_t>(n), false);
        s.used[static_cast<std::size_t>(c)] = true;
        if (s.go(c, 1.0)) return s.path;
    }
    return {};
}
