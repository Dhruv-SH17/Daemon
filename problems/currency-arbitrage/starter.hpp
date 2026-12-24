#pragma once
#include <vector>

struct Quote {
    int from;
    int to;
    double rate;  // one unit of `from` buys this many units of `to`
};

inline std::vector<int> find_arbitrage(int n, const std::vector<Quote>& quotes) {
    (void)n, (void)quotes;  // TODO
    return {};
}
