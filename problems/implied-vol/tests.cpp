#include "solution.hpp"
#include "harness.hpp"
#include <cmath>
#include <limits>
#include <optional>
#include <random>
#include <vector>

// A separate pricer, so that the tests don't rely on the submission's bs_price.
static double ref_cdf(double x) { return 0.5 * std::erfc(-x * 0.70710678118654752440); }
static double ref_d1(const Option& o, double v) {
    return (std::log(o.spot / o.strike) + (o.rate + 0.5 * v * v) * o.expiry) / (v * std::sqrt(o.expiry));
}
static double ref_price(const Option& o, double v) {
    const double a = ref_d1(o, v), b = a - v * std::sqrt(o.expiry), k = o.strike * std::exp(-o.rate * o.expiry);
    return o.type == OptionType::Call ? o.spot * ref_cdf(a) - k * ref_cdf(b) : k * ref_cdf(-b) - o.spot * ref_cdf(-a);
}
static double ref_vega(const Option& o, double v) {
    const double a = ref_d1(o, v);
    return o.spot * std::sqrt(o.expiry) * std::exp(-0.5 * a * a) * 0.39894228040143267794;
}
static double lower(const Option& o) {
    const double x = o.spot - o.strike * std::exp(-o.rate * o.expiry);
    return std::max(o.type == OptionType::Call ? x : -x, 0.0);
}
static double upper(const Option& o) {
    return o.type == OptionType::Call ? o.spot : o.strike * std::exp(-o.rate * o.expiry);
}
static std::string describe(const Option& o, double v) {
    return std::string(o.type == OptionType::Call ? "call" : "put") + " S=" + jh::show(o.spot) + " K=" +
           jh::show(o.strike) + " r=" + jh::show(o.rate) + " T=" + jh::show(o.expiry) + " true vol=" + jh::show(v);
}

// Applies both tolerances from the description.
static void check_solution(const Option& o, double price, double true_vol) {
    const std::optional<double> v = implied_vol(o, price);
    CHECK_MSG(v.has_value(), "got nullopt for " + describe(o, true_vol));
    CHECK_MSG(*v > 0.0 && *v <= 5.0, "result " + jh::show(*v) + " is outside (0, 5] for " + describe(o, true_vol));
    const double err = std::abs(ref_price(o, *v) - price);
    CHECK_MSG(err <= 1e-8, "price error " + jh::show(err) + " at vol " + jh::show(*v) + " for " + describe(o, true_vol));
    if (ref_vega(o, true_vol) >= 0.01)
        CHECK_MSG(std::abs(*v - true_vol) <= 1e-6, "got vol " + jh::show(*v) + " for " + describe(o, true_vol));
}

SAMPLE("prices a one-year at-the-money call and put") {
    CHECK_NEAR(bs_price({OptionType::Call, 100, 100, 0.05, 1.0}, 0.2), 10.450583572185565, 1e-9);
    CHECK_NEAR(bs_price({OptionType::Put, 100, 100, 0.05, 1.0}, 0.2), 5.573526022256971, 1e-9);
}

SAMPLE("recovers a 20% volatility") {
    const std::optional<double> v = implied_vol({OptionType::Call, 100, 100, 0.05, 1.0}, 10.4505835722);
    CHECK(v.has_value());
    CHECK_NEAR(*v, 0.2, 1e-6);
}

SAMPLE("rejects prices outside the no-arbitrage bounds") {
    const Option o{OptionType::Call, 100, 100, 0.05, 1.0};
    CHECK(!implied_vol(o, 100.0).has_value());
    CHECK(!implied_vol(o, 4.0).has_value());
}

// Expected values computed in Python, by the closed form and by integrating the payoff numerically.
TEST("bs_price matches reference values") {
    CHECK_NEAR(bs_price({OptionType::Call, 100, 120, 0.03, 0.5}, 0.35), 3.985705513966863, 1e-9);
    CHECK_NEAR(bs_price({OptionType::Put, 100, 80, -0.01, 2.0}, 0.25), 5.567289761231034, 1e-9);
    CHECK_NEAR(bs_price({OptionType::Call, 42, 40, 0.1, 0.5}, 0.2), 4.759422392871528, 1e-9);
    CHECK_NEAR(bs_price({OptionType::Call, 100, 105, 0.02, 1.0}, 3.0), 86.44524040602464, 1e-9);
}

TEST("bs_price with zero volatility is the lower bound") {
    CHECK_NEAR(bs_price({OptionType::Call, 100, 90, 0.05, 1.0}, 0.0), 100 - 90 * std::exp(-0.05), 1e-9);
    CHECK_NEAR(bs_price({OptionType::Put, 100, 90, 0.05, 1.0}, 0.0), 0.0, 1e-9);
    CHECK_NEAR(bs_price({OptionType::Put, 100, 130, 0.05, 1.0}, 0.0), 130 * std::exp(-0.05) - 100, 1e-9);
    CHECK_NEAR(bs_price({OptionType::Call, 100, 100, 0.0, 1.0}, 0.0), 0.0, 1e-9);
}

TEST("deep out-of-the-money options, where Newton's method diverges from a bad start") {
    check_solution({OptionType::Call, 100, 200, 0.0, 0.1}, 0.221387157746185, 1.0);
    check_solution({OptionType::Put, 100, 50, 0.0, 0.1}, 0.3532364850205765, 1.2);
    check_solution({OptionType::Call, 100, 150, 0.01, 0.25}, 1.5110425290964962, 0.6);
}

TEST("in the money, one day to expiry, and very high volatility") {
    check_solution({OptionType::Call, 100, 60, 0.02, 0.25}, 40.43659406792676, 0.5);
    check_solution({OptionType::Call, 100, 100, 0.0, 1.0 / 365}, 0.31322309543062943, 0.15);
    check_solution({OptionType::Call, 100, 105, 0.02, 1.0}, 86.44524040602464, 3.0);
}

TEST("prices on or outside a bound have no implied volatility") {
    const Option call{OptionType::Call, 100, 80, 0.05, 1.0}, put{OptionType::Put, 100, 120, 0.05, 1.0};
    const Option otm{OptionType::Put, 100, 80, 0.0, 1.0};
    for (const Option& o : {call, put, otm}) {
        CHECK(!implied_vol(o, lower(o) - 0.01).has_value());
        CHECK(!implied_vol(o, upper(o) + 0.01).has_value());
        CHECK(!implied_vol(o, -1.0).has_value());
        CHECK(!implied_vol(o, 1e9).has_value());
    }
    CHECK(!implied_vol(call, 100.0).has_value());  // exactly the upper bound
    CHECK(!implied_vol(otm, 0.0).has_value());     // exactly the lower bound
    CHECK(!implied_vol(otm, 80.0).has_value());    // exactly the upper bound, as r = 0
}

TEST("a NaN price has no implied volatility") {
    CHECK(!implied_vol({OptionType::Call, 100, 100, 0.05, 1.0}, std::numeric_limits<double>::quiet_NaN()).has_value());
}

TEST("no answer when the volatility would exceed 5") {
    const Option o{OptionType::Call, 100, 100, 0.0, 0.01};
    CHECK(!implied_vol(o, 50.0).has_value());  // a volatility of 5 only gives 19.74
    CHECK(!implied_vol(o, 19.8).has_value());
    check_solution(o, ref_price(o, 4.9), 4.9);
}

TEST("a grid of strikes, expiries, rates and volatilities") {
    int solved = 0;
    for (OptionType type : {OptionType::Call, OptionType::Put})
        for (double k : {10.0, 40.0, 70.0, 90.0, 99.0, 100.0, 101.0, 110.0, 150.0, 300.0, 1000.0})
            for (double t : {1.0 / 365, 7.0 / 365, 0.1, 0.5, 1.0, 5.0, 30.0})
                for (double r : {-0.02, 0.0, 0.05})
                    for (double v : {0.01, 0.05, 0.1, 0.2, 0.4, 0.8, 1.5, 3.0, 4.5}) {
                        const Option o{type, 100, k, r, t};
                        const double p = ref_price(o, v);
                        if (p < lower(o) + 1e-6 || p > upper(o) - 1e-6) continue;
                        check_solution(o, p, v);
                        ++solved;
                    }
    CHECK(solved > 1000);
}

TEST("20,000 random options") {
    std::mt19937_64 rng(42);
    std::uniform_real_distribution<double> u(0, 1);
    for (int i = 0; i < 20'000; ++i) {
        Option o{};
        o.type = u(rng) < 0.5 ? OptionType::Call : OptionType::Put;
        o.spot = 1 + 999 * u(rng);
        o.strike = std::min(1000.0, o.spot * std::exp(3 * u(rng) - 1.5));
        o.rate = -0.03 + 0.13 * u(rng);
        o.expiry = std::exp(std::log(0.002) + u(rng) * std::log(5000.0));  // 0.002 to 10 years
        const double v = std::exp(std::log(0.01) + u(rng) * std::log(490.0));  // 0.01 to 4.9
        const double p = ref_price(o, v);
        if (p < lower(o) + 1e-6 || p > upper(o) - 1e-6) continue;
        check_solution(o, p, v);
    }
}

static double plain_bisection(const Option& o, double price) {
    double lo = 0, hi = 5, mid = 2.5;
    for (int i = 0; i < 100; ++i) {
        mid = 0.5 * (lo + hi);
        const double err = ref_price(o, mid) - price;
        if (std::abs(err) < 1e-9) break;
        (err > 0 ? hi : lo) = mid;
    }
    return mid;
}

PERF_TEST("at least twice as fast as plain bisection") {
    std::mt19937_64 rng(5);
    std::uniform_real_distribution<double> u(0, 1);
    std::vector<std::pair<Option, double>> quotes;
    while (quotes.size() < 5000) {
        const Option o{u(rng) < 0.5 ? OptionType::Call : OptionType::Put, 100, 80 + 40 * u(rng), 0.05 * u(rng), 0.1 + 2 * u(rng)};
        const double p = ref_price(o, 0.1 + 0.5 * u(rng));
        if (p > lower(o) + 1e-3) quotes.emplace_back(o, p);
    }
    const double mine = jh::best_ns(15, [&] {
        for (const auto& [o, p] : quotes) jh::do_not_optimize(implied_vol(o, p).value_or(0.0));
    });
    const double bisect = jh::best_ns(15, [&] {
        for (const auto& [o, p] : quotes) jh::do_not_optimize(plain_bisection(o, p));
    });
    const double n = static_cast<double>(quotes.size());
    jh::metric("per solve", mine / n, "ns");
    jh::metric("plain bisection", bisect / n, "ns");
    jh::metric("speedup", bisect / mine, "x");
    CHECK_MSG(mine * 2 <= bisect, "only " + jh::show(bisect / mine) + "x as fast as plain bisection (want at least 2x)");
}
