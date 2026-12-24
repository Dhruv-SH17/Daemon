#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

static void check(const Bar& b, std::int64_t start, std::int64_t o, std::int64_t h, std::int64_t l, std::int64_t c,
                  std::uint64_t volume, double vwap) {
    CHECK_EQ(b.start_ns, start);
    CHECK_EQ(b.open, o);
    CHECK_EQ(b.high, h);
    CHECK_EQ(b.low, l);
    CHECK_EQ(b.close, c);
    CHECK_EQ(b.volume, volume);
    CHECK_NEAR(b.vwap, vwap, vwap * 1e-12);
}

SAMPLE("the example") {
    const std::vector<Trade> t{{3, 100, 10}, {7, 104, 30}, {10, 101, 5}, {35, 99, 1}};
    const auto bars = make_bars(t, 10);
    CHECK_EQ(bars.size(), 3);
    check(bars[0], 0, 100, 104, 100, 104, 40, 103);
    check(bars[1], 10, 101, 101, 101, 101, 5, 101);
    check(bars[2], 30, 99, 99, 99, 99, 1, 99);
}

SAMPLE("trades at the same time keep their order") {
    const std::vector<Trade> t{{5, 10, 1}, {5, 8, 1}, {5, 12, 1}, {5, 9, 1}};
    const auto bars = make_bars(t, 5);
    CHECK_EQ(bars.size(), 1);
    check(bars[0], 5, 10, 12, 8, 9, 4, 9.75);
}

TEST("no trades") { CHECK(make_bars({}, 10).empty()); }

TEST("large times and quantities") {
    const std::int64_t minute = 60'000'000'000, t0 = 1'700'000'000'000'000'000 / minute * minute;
    const std::vector<Trade> t{{t0 - 1, 1000, 4'000'000'000u}, {t0, 1'000'000, 4'000'000'000u}, {t0 + minute - 1, 1'000'001, 4'000'000'000u}};
    const auto bars = make_bars(t, minute);
    CHECK_EQ(bars.size(), 2);
    check(bars[0], t0 - minute, 1000, 1000, 1000, 1000, 4'000'000'000ull, 1000);
    check(bars[1], t0, 1'000'000, 1'000'001, 1'000'000, 1'000'001, 8'000'000'000ull, 1'000'000.5);
}

TEST("random trades match a map of bars") {
    std::mt19937 rng(5);
    for (int round = 0; round < 200; ++round) {
        std::vector<Trade> trades;
        std::map<std::int64_t, std::vector<Trade>> by_bar;
        std::int64_t now = static_cast<std::int64_t>(rng() % 100);
        const std::int64_t interval = 1 + static_cast<std::int64_t>(rng() % 30);
        for (int i = 0; i < 100; ++i) {
            now += static_cast<std::int64_t>(rng() % 12);
            trades.push_back({now, static_cast<std::int64_t>(100 + rng() % 20), static_cast<std::uint32_t>(1 + rng() % 50)});
            by_bar[now - now % interval].push_back(trades.back());
        }
        const auto bars = make_bars(trades, interval);
        CHECK_EQ(bars.size(), by_bar.size());
        std::size_t i = 0;
        for (const auto& [start, ts] : by_bar) {
            std::int64_t hi = 0, lo = 1000, value = 0;
            std::uint64_t vol = 0;
            for (const Trade& t : ts) {
                hi = std::max(hi, t.price);
                lo = std::min(lo, t.price);
                value += t.price * static_cast<std::int64_t>(t.qty);
                vol += t.qty;
            }
            check(bars[i++], start, ts.front().price, hi, lo, ts.back().price, vol, static_cast<double>(value) / static_cast<double>(vol));
        }
    }
}
