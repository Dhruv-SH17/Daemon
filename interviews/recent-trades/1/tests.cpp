#include "solution.hpp"
#include "harness.hpp"
#include <array>
#include <cstdint>
#include <random>
#include <vector>

SAMPLE("the example") {
    RecentTrades t(1000);
    t.add(0, 100, 10);
    t.add(400, 103, 20);
    CHECK_NEAR(t.vwap(500).value(), 102.0, 1e-9);
    CHECK_NEAR(t.vwap(1000).value(), 103.0, 1e-9);
    CHECK(!t.vwap(1400).has_value());
}

SAMPLE("no trades yet") {
    RecentTrades t(1000);
    CHECK(!t.vwap(0).has_value());
}

TEST("trades at the same time, and negative prices") {
    RecentTrades t(10);
    t.add(5, -30, 1);
    t.add(5, -10, 3);
    CHECK_NEAR(t.vwap(5).value(), -15.0, 1e-9);
    CHECK_NEAR(t.vwap(14).value(), -15.0, 1e-9);
    CHECK(!t.vwap(15).has_value());
    t.add(15, 0, 2);
    CHECK_NEAR(t.vwap(15).value(), 0.0, 1e-9);
}

TEST("random trades match a simple model") {
    std::mt19937 rng(3);
    RecentTrades t(100);
    std::vector<std::array<std::int64_t, 3>> all;
    std::int64_t now = 0;
    for (int step = 0; step < 5000; ++step) {
        now += rng() % 50 ? rng() % 8 : rng() % 300;
        if (rng() % 3) {
            all.push_back({now, static_cast<std::int64_t>(rng() % 100) - 20, static_cast<std::int64_t>(1 + rng() % 9)});
            t.add(now, all.back()[1], all.back()[2]);
        }
        double value = 0, quantity = 0;
        for (std::size_t i = all.size(); i-- > 0 && now - all[i][0] < 100;) {
            value += static_cast<double>(all[i][1] * all[i][2]);
            quantity += static_cast<double>(all[i][2]);
        }
        const auto got = t.vwap(now);
        CHECK_EQ(got.has_value(), quantity > 0);
        if (got) CHECK_NEAR(*got, value / quantity, 1e-9);
    }
}
