#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <optional>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using Price = std::optional<std::int64_t>;
std::string text(Price v) { return v ? std::to_string(*v) : "nullopt"; }
}  // namespace

#define CHECK_RANGE(r, hi, lo)                                                                                          \
    do {                                                                                                                \
        const Price jh_h = (r).high(), jh_l = (r).low(), want_h = (hi), want_l = (lo);                                  \
        CHECK_MSG(jh_h == want_h, "high(): expected " + text(want_h) + ", got " + text(jh_h));                          \
        CHECK_MSG(jh_l == want_l, "low(): expected " + text(want_l) + ", got " + text(jh_l));                           \
    } while (0)

SAMPLE("tracks the high and low as trades arrive and expire") {
    RollingHighLow r(10);
    r.add(100, 50);
    CHECK_RANGE(r, 50, 50);
    r.add(103, 70);
    CHECK_RANGE(r, 70, 50);
    r.add(108, 60);
    CHECK_RANGE(r, 70, 50);
    r.add(110, 65);  // the trade at 100 is now exactly 10 old
    CHECK_RANGE(r, 70, 60);
}

SAMPLE("advance expires trades without adding one") {
    RollingHighLow r(10);
    r.add(100, 50);
    r.add(105, 40);
    r.advance(109);
    CHECK_RANGE(r, 50, 40);
    r.advance(110);
    CHECK_RANGE(r, 40, 40);
    r.advance(115);
    CHECK_RANGE(r, std::nullopt, std::nullopt);
}

SAMPLE("time can't go backwards") {
    RollingHighLow r(10);
    r.add(100, 50);
    CHECK_THROWS_AS(r.add(99, 60), std::invalid_argument);
    CHECK_THROWS_AS(r.advance(99), std::invalid_argument);
    CHECK_RANGE(r, 50, 50);
}

TEST("an empty window has no high or low") {
    RollingHighLow r(5);
    CHECK_RANGE(r, std::nullopt, std::nullopt);
    r.advance(1000);
    CHECK_RANGE(r, std::nullopt, std::nullopt);
}

TEST("rejects a window that isn't positive") {
    CHECK_THROWS_AS(RollingHighLow(0), std::invalid_argument);
    CHECK_THROWS_AS(RollingHighLow(-1), std::invalid_argument);
}

TEST("a rejected call changes nothing") {
    RollingHighLow r(10);
    r.add(100, 50);
    r.advance(105);
    CHECK_THROWS_AS(r.add(104, 999), std::invalid_argument);  // advance also moves the current time
    CHECK_RANGE(r, 50, 50);
    r.add(105, 60);  // the current time itself is allowed
    CHECK_RANGE(r, 60, 50);
}

TEST("several trades can share a timestamp") {
    RollingHighLow r(1);
    r.add(7, 30);
    r.add(7, 10);
    r.add(7, 20);
    CHECK_RANGE(r, 30, 10);
    r.add(8, 15);
    CHECK_RANGE(r, 15, 15);
}

TEST("the newer of two equal prices keeps the extreme alive") {
    RollingHighLow r(10);
    r.add(0, 50);
    r.add(5, 50);
    r.advance(10);
    CHECK_RANGE(r, 50, 50);
    r.advance(15);
    CHECK_RANGE(r, std::nullopt, std::nullopt);
}

TEST("negative prices") {
    RollingHighLow r(10);  // spreads, and occasionally oil, trade below zero
    r.add(0, -5);
    r.add(1, -9);
    CHECK_RANGE(r, -5, -9);
    r.advance(10);
    CHECK_RANGE(r, -9, -9);
}

TEST("extreme timestamps and window lengths") {
    constexpr auto big = std::numeric_limits<std::int64_t>::max();
    RollingHighLow r(big);
    r.add(0, 1);
    r.add(5, 2);
    r.advance(big - 1);
    CHECK_RANGE(r, 2, 1);
    r.advance(big);
    CHECK_RANGE(r, 2, 2);
    RollingHighLow s(10);
    s.add(big - 3, 7);
    s.add(big, 8);
    CHECK_RANGE(s, 8, 7);
}

TEST("random trades match a full scan") {
    std::mt19937_64 rng(18);
    for (std::int64_t window : {1, 3, 20, 200}) {
        RollingHighLow r(window);
        struct T { std::int64_t ts, price; };
        std::vector<T> all;
        std::int64_t now = 0;
        for (int i = 0; i < 1500; ++i) {
            now += static_cast<std::int64_t>(rng() % 4);
            if (rng() % 50 == 0) now += window;
            if (rng() % 5 == 0) r.advance(now);
            else {
                const auto price = static_cast<std::int64_t>(rng() % 40) - 20;
                r.add(now, price);
                all.push_back({now, price});
            }
            std::optional<std::int64_t> hi, lo;
            for (const T& t : all) {
                if (now - t.ts >= window) continue;
                if (!hi || t.price > *hi) hi = t.price;
                if (!lo || t.price < *lo) lo = t.price;
            }
            CHECK_RANGE(r, hi, lo);
        }
    }
}

TEST("a window of 200,000 trades stays fast") {
    constexpr std::int64_t n = 200'000;
    for (const int direction : {1, -1}) {
        RollingHighLow r(n);
        std::int64_t sum = 0;
        for (std::int64_t t = 0; t < 2 * n; ++t) {
            r.add(t, direction * t);
            const auto hi = r.high(), lo = r.low();
            CHECK(hi.has_value() && lo.has_value());
            sum += *hi - *lo;
        }
        // The range grows from 0 to n - 1 as the window fills, then stays there.
        CHECK_EQ(sum, n * (n - 1) / 2 + n * (n - 1));
    }
}
