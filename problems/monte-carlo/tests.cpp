#include "solution.hpp"
#include "harness.hpp"
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <random>
#include <stdexcept>
#include <vector>

static const Option kCall{OptionType::Call, 100, 100, 0.05, 0.2, 1.0};
static const Option kPut{OptionType::Put, 100, 110, 0.05, 0.2, 1.0};

static double closed_form(const Option& o) {
    const double sd = o.vol * std::sqrt(o.expiry), k = o.strike * std::exp(-o.rate * o.expiry);
    const double d1 = std::log(o.spot / k) / sd + 0.5 * sd, d2 = d1 - sd;
    auto cdf = [](double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); };
    return o.type == OptionType::Call ? o.spot * cdf(d1) - k * cdf(d2) : k * cdf(-d2) - o.spot * cdf(-d1);
}

struct Normals {
    std::mt19937_64 rng;
    std::normal_distribution<double> dist{};
    std::uint64_t calls = 0;
    explicit Normals(std::uint64_t seed) : rng(seed) {}
    Normals(const Normals&) = delete;
    double operator()() { ++calls; return dist(rng); }
};

// Replays fixed draws, so the exact result is known.
struct Scripted {
    std::vector<double> z;
    std::size_t next = 0;
    Scripted(std::initializer_list<double> v) : z(v) {}
    Scripted(const Scripted&) = delete;
    double operator()() {
        CHECK_MSG(next < z.size(), "next_normal was called too many times");
        return z[next++];
    }
};

// The seeds are fixed, so these results never vary. For a random seed, a correct pricer
// would be more than 4 standard errors out about once in 16,000 runs.
SAMPLE("the estimate is within 4 standard errors of the closed form") {
    Normals source(1);
    const McResult r = mc_price(kCall, 200'000, source);
    CHECK_NEAR(r.std_error, 0.0329, 0.001);
    CHECK_NEAR(r.price, 10.450583572185565, 4 * r.std_error);
}

SAMPLE("antithetic pairs are also right, with a smaller error") {
    Normals source(1);
    const McResult r = mc_price_antithetic(kCall, 100'000, source);
    CHECK_NEAR(r.std_error, 0.0233, 0.001);
    CHECK_NEAR(r.price, 10.450583572185565, 4 * r.std_error);
}

SAMPLE("exact results for four fixed draws") {
    Scripted a{0.5, -1.0, 1.5, 0.25}, b{0.5, -1.0, 1.5, 0.25};
    const McResult plain = mc_price(kCall, 4, a);
    CHECK_NEAR(plain.price, 14.579578511594253, 1e-9);
    CHECK_NEAR(plain.std_error, 8.01041476929426, 1e-9);
    const McResult anti = mc_price_antithetic(kCall, 4, b);
    CHECK_NEAR(anti.price, 10.364638488560828, 1e-9);
    CHECK_NEAR(anti.std_error, 3.2485456332736833, 1e-9);
}

TEST("exact results for a put") {
    Scripted a{0.5, -1.0, 1.5, 0.25}, b{0.5, -1.0, 1.5, 0.25};
    const McResult plain = mc_price(kPut, 4, a);
    CHECK_NEAR(plain.price, 6.493285049639386, 1e-9);
    CHECK_NEAR(plain.std_error, 5.97511855985834, 1e-9);
    const McResult anti = mc_price_antithetic(kPut, 4, b);
    CHECK_NEAR(anti.price, 10.66656511426419, 1e-9);
    CHECK_NEAR(anti.std_error, 2.151802708712829, 1e-9);
}

TEST("draws exactly once per sample, from the caller's own source") {
    Normals source(3);
    mc_price(kCall, 1000, source);
    CHECK_EQ(source.calls, 1000);
    mc_price_antithetic(kCall, 1000, source);
    CHECK_EQ(source.calls, 2000);
    int calls = 0;
    mc_price(kCall, 10, [&calls] { ++calls; return 0.1 * calls; });  // a temporary works too
    CHECK_EQ(calls, 10);
}

TEST("fewer than two samples throws before drawing") {
    Normals source(3);
    for (std::size_t n : {std::size_t{0}, std::size_t{1}}) {
        CHECK_THROWS_AS(mc_price(kCall, n, source), std::invalid_argument);
        CHECK_THROWS_AS(mc_price_antithetic(kCall, n, source), std::invalid_argument);
    }
    CHECK_EQ(source.calls, 0);
    CHECK(std::isfinite(mc_price(kCall, 2, source).std_error));
}

TEST("zero volatility gives the discounted intrinsic value and no error") {
    const Option o{OptionType::Call, 100, 90, 0.05, 0.0, 1.0};
    for (std::uint64_t seed = 0; seed < 5; ++seed) {
        Normals source(seed);
        for (const McResult& r : {mc_price(o, 1003, source), mc_price_antithetic(o, 1003, source)}) {
            CHECK_NEAR(r.price, 100 - 90 * std::exp(-0.05), 1e-9);
            CHECK_NEAR(r.std_error, 0.0, 1e-6);  // also fails for NaN
        }
    }
}

TEST("prices a range of options") {
    std::uint64_t seed = 100;
    for (OptionType type : {OptionType::Call, OptionType::Put})
        for (double k : {80.0, 100.0, 120.0})
            for (double r : {-0.01, 0.04})
                for (double t : {0.25, 2.0}) {
                    const Option o{type, 100, k, r, 0.3, t};
                    Normals source(seed++);
                    const McResult plain = mc_price(o, 20'000, source);
                    const McResult anti = mc_price_antithetic(o, 20'000, source);
                    CHECK_NEAR(plain.price, closed_form(o), 4 * plain.std_error);
                    CHECK_NEAR(anti.price, closed_form(o), 4 * anti.std_error);
                    CHECK(plain.std_error > 0 && plain.std_error < 0.5);
                    CHECK(anti.std_error > 0 && anti.std_error < 0.5);
                }
}

// Runs a pricer many times and measures its real errors in units of the standard error it reports.
// If the standard errors are honest, the root mean square of those is 1.
template <class Pricer>
static double rms_z(Pricer price, const Option& o) {
    constexpr int kRuns = 1000;
    const double truth = closed_form(o);
    Normals source(2024);
    double sum = 0;
    for (int i = 0; i < kRuns; ++i) {
        const McResult r = price(o, source);
        const double z = (r.price - truth) / r.std_error;
        sum += z * z;
    }
    return std::sqrt(sum / kRuns);
}

// The sampling error of an RMS over 1,000 runs is about 1 / sqrt(2 * 1000) = 0.022, so 0.1 is over 4 of those.
TEST("the reported standard error matches the real error") {
    CHECK_NEAR(rms_z([](const Option& o, Normals& s) { return mc_price(o, 1000, s); }, kCall), 1.0, 0.1);
    CHECK_NEAR(rms_z([](const Option& o, Normals& s) { return mc_price_antithetic(o, 1000, s); }, kCall), 1.0, 0.1);
}

TEST("antithetic pairs reduce the error for the same number of payoffs") {
    // Theoretical ratios, from numerical integration in Python.
    struct Case { Option o; double ratio; };
    for (const auto& [o, ratio] : {Case{kCall, 0.7064}, Case{{OptionType::Call, 100, 80, 0.05, 0.2, 1.0}, 0.3392},
                                   Case{{OptionType::Put, 100, 100, 0.05, 0.2, 1.0}, 0.7652}}) {
        Normals a(77), b(78);
        const double plain = mc_price(o, 200'000, a).std_error;
        const double anti = mc_price_antithetic(o, 100'000, b).std_error;
        CHECK_NEAR(anti / plain, ratio, 0.02);
    }
}

TEST("matches a direct calculation with 300,000 samples") {
    constexpr std::size_t n = 300'000;
    std::vector<double> x(n);
    Normals source(9), same(9);
    for (double& v : x) {
        const double st = 100 * std::exp(0.03 + 0.2 * source());
        v = std::exp(-0.05) * std::max(st - 100, 0.0);
    }
    long double mean = 0, sq = 0;
    for (double v : x) mean += v;
    mean /= n;
    for (double v : x) sq += (v - mean) * (v - mean);
    const McResult r = mc_price(kCall, n, same);
    CHECK_NEAR(r.price, static_cast<double>(mean), 1e-9);
    CHECK_NEAR(r.std_error, static_cast<double>(std::sqrt(sq / (n - 1) / n)), 1e-9);
}
