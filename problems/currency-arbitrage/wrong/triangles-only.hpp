#pragma once
#include <vector>

struct Quote {
    int from;
    int to;
    double rate;  // one unit of `from` buys this many units of `to`
};

inline std::vector<int> find_arbitrage(int n, const std::vector<Quote>& quotes) {
    std::vector<std::vector<double>> r(static_cast<std::size_t>(n), std::vector<double>(static_cast<std::size_t>(n), 0));
    for (const Quote& q : quotes) r[static_cast<std::size_t>(q.from)][static_cast<std::size_t>(q.to)] = q.rate;
    const auto m = static_cast<std::size_t>(n);
    for (std::size_t a = 0; a < m; ++a)
        for (std::size_t b = 0; b < m; ++b) {
            if (r[a][b] * r[b][a] > 1 + 1e-9) return {static_cast<int>(a), static_cast<int>(b)};
            for (std::size_t c = 0; c < m; ++c)
                if (a != b && b != c && a != c && r[a][b] * r[b][c] * r[c][a] > 1 + 1e-9)
                    return {static_cast<int>(a), static_cast<int>(b), static_cast<int>(c)};
        }
    return {};
}
