#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

namespace {
std::string text(const std::vector<Bar>& bars) {
    std::string s;
    for (const Bar& b : bars) {
        s += "[" + std::to_string(b.start) + "] " + std::to_string(b.open) + " " + std::to_string(b.high) + " " +
             std::to_string(b.low) + " " + std::to_string(b.close) + " x" + std::to_string(b.volume) + "  ";
    }
    return s;
}
}  // namespace

using S = std::string;

SAMPLE("two bars, with an empty interval between them") {
    CHECK_EQ(text(make_bars({{1, 100, 5}, {7, 103, 2}, {9, 99, 1}, {23, 101, 4}}, 10)),
             S("[0] 100 103 99 99 x8  [20] 101 101 101 101 x4  "));
}

TEST("no trades") { CHECK_EQ(text(make_bars({}, 10)), S()); }

TEST("one trade") { CHECK_EQ(text(make_bars({{35, 7, 2}}, 10)), S("[30] 7 7 7 7 x2  ")); }

TEST("a trade exactly on the boundary starts a new bar") {
    CHECK_EQ(text(make_bars({{0, 5, 1}, {9, 6, 1}, {10, 7, 1}, {20, 8, 1}}, 10)),
             S("[0] 5 6 5 6 x2  [10] 7 7 7 7 x1  [20] 8 8 8 8 x1  "));
}

TEST("several trades at the same time") {
    CHECK_EQ(text(make_bars({{3, 5, 1}, {3, 9, 1}, {3, 2, 1}, {3, 4, 1}}, 1)), S("[3] 5 9 2 4 x4  "));
}

TEST("matches a simple reference") {
    std::mt19937 rng(37);
    for (int round = 0; round < 200; ++round) {
        const auto width = static_cast<std::int64_t>(1 + rng() % 12);
        std::vector<Trade> trades;
        std::map<std::int64_t, Bar> want;
        std::int64_t now = 0;
        for (int i = 0; i < 60; ++i) {
            now += static_cast<std::int64_t>(rng() % 6);
            const Trade t{now, static_cast<std::int64_t>(50 + rng() % 100), static_cast<std::int64_t>(1 + rng() % 9)};
            trades.push_back(t);
            const std::int64_t start = now - now % width;
            Bar& b = want.try_emplace(start, Bar{start, t.price, t.price, t.price, t.price, 0}).first->second;
            b = {start, b.open, std::max(b.high, t.price), std::min(b.low, t.price), t.price, b.volume + t.quantity};
        }
        std::vector<Bar> expected;
        for (const auto& [start, b] : want) expected.push_back(b);
        CHECK_EQ(text(make_bars(trades, width)), text(expected));
    }
}
