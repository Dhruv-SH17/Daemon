#include "solution.hpp"
#include "harness.hpp"

SAMPLE("the example") {
    CHECK_NEAR(norm_cdf(0), 0.5, 1e-12);
    CHECK_NEAR(norm_cdf(1.96), 0.9750021048517795, 1e-9);
    CHECK_NEAR(bs_price(Kind::call, 100, 100, 0.05, 0.2, 1), 10.4505835722, 1e-9);
    CHECK_NEAR(bs_price(Kind::put, 100, 100, 0.05, 0.2, 1), 5.5735260223, 1e-9);
}

SAMPLE("no uncertainty") {
    CHECK_NEAR(bs_price(Kind::call, 110, 100, 0, 0.2, 0), 10, 1e-9);
    CHECK_NEAR(bs_price(Kind::put, 110, 100, 0, 0.2, 0), 0, 1e-9);
    CHECK_NEAR(bs_price(Kind::call, 100, 100, 0.05, 0, 1), 100 - 100 * std::exp(-0.05), 1e-9);
}

TEST("the tails of the normal distribution") {
    const struct { double x, p; } known[] = {
        {-1, 0.15865525393145707}, {-5, 2.866515718791939e-07}, {-10, 7.619853024160595e-24}, {-20, 2.753624118606332e-89}, {-30, 4.9067139271487634e-198}, {30, 1}};
    for (const auto& k : known) CHECK_NEAR(norm_cdf(k.x), k.p, k.p * 1e-9);
}

TEST("other prices") {
    CHECK_NEAR(bs_price(Kind::call, 100, 110, 0.02, 0.3, 0.5), 5.0712355599, 1e-9);
    CHECK_NEAR(bs_price(Kind::put, 100, 90, 0.03, 0.25, 0.25), 1.1788365883, 1e-9);
    CHECK_NEAR(bs_price(Kind::call, 50, 60, 0, 0.4, 2), 7.8606198769, 1e-9);
    CHECK_NEAR(bs_price(Kind::put, 50, 60, 0, 0.4, 2), 17.8606198769, 1e-9);
}

TEST("exactly at the strike with no volatility isn't NaN") {
    CHECK_NEAR(bs_price(Kind::call, 100, 100, 0, 0, 1), 0, 1e-12);
    CHECK_NEAR(bs_price(Kind::put, 100, 100, 0, 0.2, 0), 0, 1e-12);
    CHECK_NEAR(bs_price(Kind::put, 90, 100, 0, 0, 0), 10, 1e-12);
}

TEST("put-call parity, and the bounds") {
    for (double s : {20.0, 80.0, 100.0, 130.0, 500.0})
        for (double sigma : {0.0, 0.01, 0.2, 1.5})
            for (double t : {0.0, 0.01, 1.0, 5.0}) {
                const double pv = 100 * std::exp(-0.04 * t);
                const double c = bs_price(Kind::call, s, 100, 0.04, sigma, t), p = bs_price(Kind::put, s, 100, 0.04, sigma, t);
                CHECK_NEAR(c - p, s - pv, 1e-9);
                CHECK(c >= std::max(s - pv, 0.0) - 1e-9 && c <= s);
                CHECK(p >= std::max(pv - s, 0.0) - 1e-9 && p <= pv);
            }
}
