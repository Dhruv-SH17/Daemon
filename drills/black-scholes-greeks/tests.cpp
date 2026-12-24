#include "solution.hpp"
#include "harness.hpp"

static void check(const Greeks& g, double delta, double gamma, double vega, double theta, double rho) {
    CHECK_NEAR(g.delta, delta, 1e-8);
    CHECK_NEAR(g.gamma, gamma, 1e-8);
    CHECK_NEAR(g.vega, vega, 1e-8);
    CHECK_NEAR(g.theta, theta, 1e-8);
    CHECK_NEAR(g.rho, rho, 1e-8);
}

SAMPLE("a call at the money") {
    check(bs_greeks(Kind::call, 100, 100, 0.05, 0.2, 1), 0.6368306512, 0.0187620173, 37.5240346917, -6.4140275464, 53.2324815454);
}

SAMPLE("a put at the money") {
    check(bs_greeks(Kind::put, 100, 100, 0.05, 0.2, 1), -0.3631693488, 0.0187620173, 37.5240346917, -1.6578804239, -41.8904609047);
}

TEST("other options") {
    check(bs_greeks(Kind::call, 100, 110, 0.02, 0.3, 0.5), 0.383580665, 0.0179997578, 26.9996367018, -8.7656276293, 16.643415468);
    check(bs_greeks(Kind::put, 100, 90, 0.03, 0.25, 0.25), -0.1671762248, 0.0200274703, 12.5171689459, -5.7216907008, -4.4741147682);
    check(bs_greeks(Kind::put, 50, 60, 0, 0.4, 2), -0.5157379031, 0.0140937631, 28.18752612, -2.818752612, -87.2950300638);
}

static double price(Kind k, double s, double x, double r, double v, double t) {
    const double sd = v * std::sqrt(t), d1 = (std::log(s / x) + r * t) / sd + sd / 2, d2 = d1 - sd;
    const auto cdf = [](double z) { return 0.5 * std::erfc(-z / std::sqrt(2.0)); };
    const double call = s * cdf(d1) - x * std::exp(-r * t) * cdf(d2);
    return k == Kind::call ? call : call - s + x * std::exp(-r * t);
}

TEST("agrees with bumping each input") {
    for (Kind k : {Kind::call, Kind::put})
        for (double s : {80.0, 100.0, 125.0})
            for (double t : {0.1, 1.0, 3.0}) {
                const double x = 100, r = 0.04, v = 0.3, h = 1e-4;
                const Greeks g = bs_greeks(k, s, x, r, v, t);
                CHECK_NEAR(g.delta, (price(k, s + h, x, r, v, t) - price(k, s - h, x, r, v, t)) / (2 * h), 1e-5);
                CHECK_NEAR(g.gamma, (bs_greeks(k, s + h, x, r, v, t).delta - bs_greeks(k, s - h, x, r, v, t).delta) / (2 * h), 1e-5);
                CHECK_NEAR(g.vega, (price(k, s, x, r, v + h, t) - price(k, s, x, r, v - h, t)) / (2 * h), 1e-3);
                CHECK_NEAR(g.theta, -(price(k, s, x, r, v, t + h) - price(k, s, x, r, v, t - h)) / (2 * h), 1e-3);
                CHECK_NEAR(g.rho, (price(k, s, x, r + h, v, t) - price(k, s, x, r - h, v, t)) / (2 * h), 1e-3);
            }
}
