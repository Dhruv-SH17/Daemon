#include "solution.hpp"
#include "harness.hpp"
#include <random>

namespace {
// The bid of each matched quote, or -1.
std::vector<std::int64_t> bids(const std::vector<Trade>& t, const std::vector<Quote>& q) {
    std::vector<std::int64_t> out;
    const auto rows = asof_join(t, q);
    CHECK_EQ(rows.size(), t.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        CHECK_EQ(rows[i].trade.price, t[i].price);
        CHECK_EQ(rows[i].trade.time, t[i].time);
        out.push_back(rows[i].quote ? rows[i].quote->bid : -1);
    }
    return out;
}
}  // namespace

using V = std::vector<std::int64_t>;

SAMPLE("three trades") {
    CHECK_EQ(bids({{5, 100}, {10, 101}, {30, 102}}, {{10, 99, 101}, {20, 100, 102}}), (V{-1, 99, 100}));
}

TEST("empty inputs") {
    CHECK_EQ(bids({}, {{1, 2, 3}}), V{});
    CHECK_EQ(bids({{1, 5}, {2, 6}}, {}), (V{-1, -1}));
}

TEST("repeated times use the last quote") {
    CHECK_EQ(bids({{10, 1}, {10, 2}, {11, 3}}, {{10, 50, 60}, {10, 51, 60}, {10, 52, 60}, {12, 53, 60}}), (V{52, 52, 52}));
}

TEST("matches a slow reference") {
    std::mt19937 rng(11);
    for (int round = 0; round < 300; ++round) {
        std::vector<Trade> t;
        std::vector<Quote> q;
        std::int64_t now = 0;
        for (std::size_t i = rng() % 20; i > 0; --i) t.push_back({now += rng() % 3, static_cast<std::int64_t>(i)});
        now = 0;
        for (std::size_t i = rng() % 20; i > 0; --i) q.push_back({now += rng() % 3, static_cast<std::int64_t>(i), 0});
        V want;
        for (const Trade& x : t) {
            std::int64_t bid = -1;
            for (const Quote& y : q) if (y.time <= x.time) bid = y.bid;
            want.push_back(bid);
        }
        CHECK_EQ(bids(t, q), want);
    }
}

TEST("one pass over a long day") {
    std::vector<Trade> t;
    std::vector<Quote> q;
    for (int i = 0; i < 100'000; ++i) {
        t.push_back({i * 2 + 1, i});
        q.push_back({i * 2, i, i + 1});
    }
    const auto rows = asof_join(t, q);
    CHECK_EQ(rows.size(), t.size());
    for (std::size_t i = 0; i < rows.size(); i += 999) CHECK_EQ(rows[i].quote->bid, static_cast<std::int64_t>(i));
}
