#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

SAMPLE("the example") {
    RecentTrades t(1000, 1000);
    t.add(0, 100, 10);
    t.add(400, 103, 20);
    CHECK_NEAR(t.vwap(500).value(), 102.0, 1e-9);
    CHECK_NEAR(t.vwap(1000).value(), 103.0, 1e-9);
    CHECK(!t.vwap(1400).has_value());
}

SAMPLE("no trades yet") {
    RecentTrades t(1000, 1000);
    CHECK(!t.vwap(0).has_value());
}

TEST("trades at the same time, and negative prices") {
    RecentTrades t(10, 10);
    t.add(5, -30, 1);
    t.add(5, -10, 3);
    CHECK_NEAR(t.vwap(5).value(), -15.0, 1e-9);
    CHECK_NEAR(t.vwap(14).value(), -15.0, 1e-9);
    CHECK(!t.vwap(15).has_value());
    t.add(15, 0, 2);
    CHECK_NEAR(t.vwap(15).value(), 0.0, 1e-9);
}

SAMPLE("the next highest takes over when the highest expires") {
    RecentTrades t(100, 100);
    CHECK(!t.high(0).has_value());
    t.add(0, 50, 1);
    t.add(10, 90, 1);
    t.add(20, 60, 1);
    t.add(30, 70, 1);
    CHECK_EQ(t.high(30).value(), 90);
    CHECK_EQ(t.low(30).value(), 50);
    CHECK_EQ(t.high(110).value(), 70);
    CHECK_EQ(t.low(110).value(), 60);
    CHECK_EQ(t.low(120).value(), 70);
    CHECK(!t.low(130).has_value());
}

TEST("equal prices") {
    RecentTrades t(10, 10);
    t.add(0, 5, 1);
    t.add(6, 5, 1);
    CHECK_EQ(t.high(12).value(), 5);
    CHECK_EQ(t.low(12).value(), 5);
    CHECK(!t.high(16).has_value());
}

SAMPLE("the window moves one bucket at a time") {
    RecentTrades t(1000, 10);
    t.add(150, 100, 1);
    CHECK_NEAR(t.vwap(1099).value(), 100.0, 1e-9);
    CHECK_EQ(t.high(1099).value(), 100);
    CHECK(!t.vwap(1100).has_value());
    CHECK(!t.low(1100).has_value());
}

TEST("old buckets don't come back after a quiet spell") {
    RecentTrades t(40, 4);
    for (std::int64_t time = 0; time < 40; time += 10) t.add(time, 500 + time, 1);
    CHECK(!t.high(1000).has_value());
    t.add(1000, 7, 2);
    CHECK_EQ(t.high(1000).value(), 7);
    CHECK_NEAR(t.vwap(1039).value(), 7.0, 1e-9);
    CHECK(!t.vwap(1040).has_value());
}

TEST("one bucket") {
    RecentTrades t(10, 1);
    t.add(9, 5, 1);
    CHECK_EQ(t.low(9).value(), 5);
    CHECK(!t.low(10).has_value());
}

TEST("random trades match a simple model") {
    std::mt19937 rng(3);
    RecentTrades t(100, 10);
    std::vector<std::array<std::int64_t, 3>> all;
    std::int64_t now = 0;
    for (int step = 0; step < 5000; ++step) {
        now += rng() % 50 ? rng() % 8 : rng() % 300;
        if (rng() % 3) {
            all.push_back({now, static_cast<std::int64_t>(rng() % 100) - 20, static_cast<std::int64_t>(1 + rng() % 9)});
            t.add(now, all.back()[1], all.back()[2]);
        }
        double value = 0, quantity = 0;
        std::optional<std::int64_t> high, low;
        for (std::size_t i = all.size(); i-- > 0 && all[i][0] / 10 > now / 10 - 10;) {
            value += static_cast<double>(all[i][1] * all[i][2]);
            quantity += static_cast<double>(all[i][2]);
            high = std::max(high.value_or(all[i][1]), all[i][1]);
            low = std::min(low.value_or(all[i][1]), all[i][1]);
        }
        const auto got = t.vwap(now);
        CHECK_EQ(got.has_value(), quantity > 0);
        if (got) CHECK_NEAR(*got, value / quantity, 1e-9);
        CHECK_MSG(t.high(now) == high, "high is wrong at step " + std::to_string(step));
        CHECK_MSG(t.low(now) == low, "low is wrong at step " + std::to_string(step));
    }
}

TEST("nothing allocates after the constructor") {
    RecentTrades t(6000, 60);
    const std::size_t before = jh::alloc_count();
    for (std::int64_t time = 0; time < 30'000; time += 3) {
        t.add(time, time % 97, 1);
        jh::do_not_optimize(t.vwap(time));
        jh::do_not_optimize(t.high(time));
        jh::do_not_optimize(t.low(time));
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

// Compares with one scan of the window.
PERF_TEST("100,000 trades in the window don't slow each call") {
    constexpr std::int64_t n = 100'000;
    RecentTrades t(n, 50);
    std::mt19937 rng(1);
    std::vector<std::int64_t> scan;
    for (std::int64_t i = 0; i < n; ++i) {
        scan.push_back(rng() % 1000);
        t.add(i, scan.back(), 1);
    }
    const double scan_ns = jh::best_ns(20, [&] {
        std::int64_t best = 0;
        for (std::int64_t p : scan) {
            best = std::max(best, p);
            jh::do_not_optimize(best);
        }
    });
    std::int64_t now = n;
    constexpr int calls = 2000;
    const double call_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < calls; ++i, ++now) {
            t.add(now, scan[static_cast<std::size_t>(now % n)], 1);
            jh::do_not_optimize(t.vwap(now));
            jh::do_not_optimize(t.high(now));
            jh::do_not_optimize(t.low(now));
        }
    }) / calls;
    jh::metric("a scan of the window", scan_ns, "ns");
    jh::metric("a trade and all three figures", call_ns, "ns");
    CHECK_MSG(call_ns * 10 < scan_ns, "a trade and all three figures should be at least 10 times faster than a scan of the window");
}
