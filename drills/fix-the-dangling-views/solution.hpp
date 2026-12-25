#pragma once
#include <algorithm>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

struct Quote {
    std::string symbol;
    long bid;
    long ask;
};

class QuoteBoard {
public:
    void add(Quote q) { quotes_.push_back(std::move(q)); }

    auto with_bid_above(long limit) const {
        return quotes_ | std::views::filter([limit](const Quote& q) { return q.bid > limit; });
    }

    auto symbols_by_spread() const {
        std::vector<Quote> sorted = quotes_;
        std::ranges::stable_sort(sorted, {}, [](const Quote& q) { return q.ask - q.bid; });
        return std::move(sorted) | std::views::transform(&Quote::symbol);
    }

    auto spreads() const {
        return quotes_ | std::views::transform([](const Quote& q) { return q.ask - q.bid; });
    }

private:
    std::vector<Quote> quotes_;
};
