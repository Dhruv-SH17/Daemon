#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Legs = std::vector<Leg>;
static void check(const Legs& legs, std::optional<double> best, std::optional<double> worst) {
    const Extremes e = extremes(legs);
    CHECK_MSG(e.best.has_value() == best.has_value(), best ? "said that a limited profit is unlimited" : "missed an unlimited profit");
    CHECK_MSG(e.worst.has_value() == worst.has_value(), worst ? "said that a limited loss is unlimited" : "missed an unlimited loss");
    if (best) CHECK_NEAR(*e.best, *best, 1e-9);
    if (worst) CHECK_NEAR(*e.worst, *worst, 1e-9);
}

SAMPLE("a call spread") {
    const Legs spread{{Kind::call, 100, 1, 5}, {Kind::call, 110, -1, 2}};
    CHECK_NEAR(profit_at(spread, 105), 2, 1e-9);
    CHECK_NEAR(profit_at(spread, 90), -3, 1e-9);
    check(spread, 7, -3);
}

SAMPLE("single options") {
    check({{Kind::call, 100, -1, 5}}, 5, {});
    check({{Kind::call, 100, 1, 5}}, {}, -5);
    check({{Kind::put, 100, 1, 4}}, 96, -4);
    check({{Kind::put, 100, -1, 4}}, 4, -96);
}

TEST("known strategies") {
    check({}, 0, 0);
    check({{Kind::stock, 0, 1, 100}}, {}, -100);
    check({{Kind::stock, 0, 1, 100}, {Kind::call, 105, -1, 3}}, 8, -97);  // covered call
    check({{Kind::call, 100, 1, 4}, {Kind::put, 100, 1, 3}}, {}, -7);     // straddle
    check({{Kind::call, 90, 1, 12}, {Kind::call, 100, -2, 5}, {Kind::call, 110, 1, 2}}, 6, -4);  // butterfly
    check({{Kind::stock, 0, 1, 100}, {Kind::put, 100, 1, 6}, {Kind::call, 100, -1, 7}}, 1, 1);   // locked in
}

TEST("premiums scale with quantity") {
    CHECK_NEAR(profit_at(Legs{{Kind::put, 50, -3, 2}}, 45), -9, 1e-9);
    check({{Kind::put, 50, -3, 2}}, 6, -144);
}

TEST("random strategies match a fine grid") {
    std::mt19937 rng(9);
    for (int round = 0; round < 3000; ++round) {
        Legs legs;
        int slope = 0;
        for (std::size_t n = rng() % 5; n > 0; --n) {
            const Leg l{static_cast<Kind>(rng() % 3), static_cast<double>(1 + rng() % 40), static_cast<int>(rng() % 7) - 3, static_cast<double>(rng() % 10)};
            if (l.kind != Kind::put) slope += l.qty;
            legs.push_back(l);
        }
        double hi = -1e18, lo = 1e18;
        for (int s = 0; s <= 60; ++s) {
            hi = std::max(hi, profit_at(legs, s));
            lo = std::min(lo, profit_at(legs, s));
        }
        check(legs, slope > 0 ? std::nullopt : std::optional(hi), slope < 0 ? std::nullopt : std::optional(lo));
    }
}
