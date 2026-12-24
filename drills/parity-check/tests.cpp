#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("the example is a conversion") {
    const Result r = check_parity({6.0, 6.1}, {3.0, 3.1}, {101.9, 102.0}, 100, 0, 1);
    CHECK_EQ(r.trade, Trade::conversion);
    CHECK_NEAR(r.profit, 0.9, 1e-9);
}

SAMPLE("fair prices give no trade") {
    const Result r = check_parity({4.9, 5.1}, {2.9, 3.1}, {101.95, 102.05}, 100, 0, 1);
    CHECK_EQ(r.trade, Trade::none);
    CHECK_NEAR(r.profit, 0, 0);
}

TEST("a reversal") {
    // Receive 105 + 4 - 5.5 = 103.5 today, and owe 100 later.
    const Result r = check_parity({5.4, 5.5}, {4.0, 4.1}, {105.0, 105.1}, 100, 0, 1);
    CHECK_EQ(r.trade, Trade::reversal);
    CHECK_NEAR(r.profit, 3.5, 1e-9);
}

TEST("the strike is discounted") {
    // 100 * exp(-0.05) = 95.1229..., so these prices are fair.
    const double pv = 100 * std::exp(-0.05);
    const double c = 10.4505835722, p = 5.5735260223;
    CHECK_NEAR(c - p, 100 - pv, 1e-9);
    CHECK_EQ(check_parity({c - 0.01, c + 0.01}, {p - 0.01, p + 0.01}, {99.99, 100.01}, 100, 0.05, 1).trade, Trade::none);
    const Result r = check_parity({c + 1, c + 1}, {p, p}, {100, 100}, 100, 0.05, 1);
    CHECK_EQ(r.trade, Trade::conversion);
    CHECK_NEAR(r.profit, 1, 1e-8);
}

TEST("a profit at mid prices can vanish in the spread") {
    // At mid prices there's 0.2 to make. Paying the spreads costs 0.3.
    CHECK_EQ(check_parity({5.1, 5.3}, {2.9, 3.1}, {101.95, 102.05}, 100, 0, 1).trade, Trade::none);
    CHECK_EQ(check_parity({4.7, 4.9}, {2.9, 3.1}, {101.95, 102.05}, 100, 0, 1).trade, Trade::none);
}

TEST("random prices, checked by adding up the cash at expiry") {
    std::mt19937 rng(3);
    const auto u = [&](double lo, double hi) { return lo + (hi - lo) * (static_cast<double>(rng()) / 4294967296.0); };
    int seen[3] = {};
    for (int i = 0; i < 5000; ++i) {
        const double k = u(80, 120), r = u(0, 0.1), t = u(0.1, 2);
        const auto quote = [&](double mid) { const double h = u(0, 0.3); return Quote{mid - h, mid + h}; };
        const double p = u(1, 20), s = u(80, 120);
        const Quote call = quote(p + s - k * std::exp(-r * t) + u(-1, 1)), put = quote(p), stock = quote(s);
        const Result got = check_parity(call, put, stock, k, r, t);
        ++seen[static_cast<int>(got.trade)];
        const double end = u(50, 150);
        const double c1 = std::max(end - k, 0.0), p1 = std::max(k - end, 0.0), d = std::exp(-r * t);
        const double conv = -stock.ask - put.ask + call.bid + d * (end + p1 - c1);
        const double rev = stock.bid + put.bid - call.ask + d * (-end - p1 + c1);
        if (conv > 1e-6) { CHECK_EQ(got.trade, Trade::conversion); CHECK_NEAR(got.profit, conv, 1e-9); }
        else if (rev > 1e-6) { CHECK_EQ(got.trade, Trade::reversal); CHECK_NEAR(got.profit, rev, 1e-9); }
        else if (conv < 0 && rev < 0) CHECK_EQ(got.trade, Trade::none);
    }
    CHECK(seen[0] > 100 && seen[1] > 100 && seen[2] > 100);
}
