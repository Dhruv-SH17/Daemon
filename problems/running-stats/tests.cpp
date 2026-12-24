#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <vector>

SAMPLE("mean and sample variance of four values") {
    RunningStats s;
    for (double x : {4.0, 7.0, 13.0, 16.0}) s.add(x);
    CHECK_EQ(s.count(), 4);
    CHECK_NEAR(s.mean(), 10.0, 1e-11);
    CHECK_NEAR(s.variance(), 30.0, 3e-5);
}

SAMPLE("the same spread around one billion") {
    RunningStats s;
    for (double x : {4.0, 7.0, 13.0, 16.0}) s.add(1e9 + x);
    CHECK_NEAR(s.mean(), 1e9 + 10.0, 1e-3);
    CHECK_NEAR(s.variance(), 30.0, 3e-5);
}

SAMPLE("merging two halves") {
    RunningStats a, b;
    a.add(4);
    a.add(7);
    b.add(13);
    b.add(16);
    a.merge(b);
    CHECK_EQ(a.count(), 4);
    CHECK_NEAR(a.mean(), 10.0, 1e-11);
    CHECK_NEAR(a.variance(), 30.0, 3e-5);
}

SAMPLE("EWMA with a half-life of 10 ns") {
    Ewma e(10);
    e.add(0, 1);
    CHECK_NEAR(e.value(), 1.0, 1e-9);
    e.add(10, 3);
    CHECK_NEAR(e.value(), 7.0 / 3.0, 1e-9);
}

TEST("no values, and one value") {
    RunningStats s;
    CHECK_EQ(s.count(), 0);
    CHECK_EQ(s.mean(), 0.0);
    CHECK_EQ(s.variance(), 0.0);
    s.add(-3.5);
    CHECK_EQ(s.count(), 1);
    CHECK_NEAR(s.mean(), -3.5, 1e-12);
    CHECK_EQ(s.variance(), 0.0);
}

// Values are 1e9 + k / 8 for a small integer k, which a double holds exactly.
// The expected results then come from exact integer sums.
struct Exact {
    __int128 n = 0, sum = 0, sq = 0;
    void add(std::int64_t k) { ++n; sum += k; sq += static_cast<__int128>(k) * k; }
    double mean() const { return 1e9 + static_cast<double>(sum) / static_cast<double>(n) / 8.0; }
    double variance() const {
        return static_cast<double>(n * sq - sum * sum) / static_cast<double>(n * (n - 1)) / 64.0;
    }
};
static double value_of(std::int64_t k) { return 1e9 + static_cast<double>(k) / 8.0; }

static void check_against(const RunningStats& s, const Exact& e) {
    CHECK_EQ(s.count(), static_cast<std::uint64_t>(e.n));
    CHECK_NEAR(s.mean(), e.mean(), 1e-12 * e.mean());
    CHECK_NEAR(s.variance(), e.variance(), 1e-6 * e.variance());
}

TEST("300,000 random values around one billion") {
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> k(-100, 100);
    RunningStats s;
    Exact e;
    for (int i = 0; i < 300'000; ++i) {
        const int v = k(rng);
        s.add(value_of(v));
        e.add(v);
    }
    check_against(s, e);
}

TEST("a constant stream has no variance") {
    RunningStats s;
    for (int i = 0; i < 100'000; ++i) s.add(1e9 + 0.1);
    CHECK_NEAR(s.mean(), 1e9 + 0.1, 1e-3);
    CHECK(s.variance() >= 0.0);  // also false for NaN
    CHECK_NEAR(s.variance(), 0.0, 1e-6);
}

TEST("merging with an empty side") {
    RunningStats a, empty;
    a.add(1);
    a.add(3);
    a.merge(empty);
    CHECK_EQ(a.count(), 2);
    CHECK_NEAR(a.mean(), 2.0, 1e-12);
    CHECK_NEAR(a.variance(), 2.0, 2e-6);
    RunningStats b;
    b.merge(a);
    CHECK_EQ(b.count(), 2);
    CHECK_NEAR(b.mean(), 2.0, 1e-12);
    CHECK_NEAR(b.variance(), 2.0, 2e-6);
    RunningStats c;
    c.merge(empty);
    CHECK_EQ(c.count(), 0);
    CHECK_EQ(c.mean(), 0.0);
    CHECK_EQ(c.variance(), 0.0);
}

TEST("merging leaves the other side alone, and adding still works afterwards") {
    RunningStats a, b;
    a.add(4);
    b.add(7);
    b.add(13);
    a.merge(b);
    CHECK_EQ(b.count(), 2);
    CHECK_NEAR(b.mean(), 10.0, 1e-11);
    CHECK_NEAR(b.variance(), 18.0, 1.8e-5);
    a.add(16);
    CHECK_EQ(a.count(), 4);
    CHECK_NEAR(a.mean(), 10.0, 1e-11);
    CHECK_NEAR(a.variance(), 30.0, 3e-5);
}

TEST("random splits merge to the same answer as one pass") {
    std::mt19937 rng(11);
    std::uniform_int_distribution<int> k(-40, 40);
    for (int round = 0; round < 200; ++round) {
        std::array<RunningStats, 5> parts;
        Exact e;
        const int n = 2 + static_cast<int>(rng() % 500);
        for (int i = 0; i < n; ++i) {
            const auto p = rng() % parts.size();
            const int v = k(rng) + 100 * static_cast<int>(p);  // the parts have different means
            parts[p].add(value_of(v));
            e.add(v);
        }
        RunningStats total;
        for (const auto& p : parts) total.merge(p);
        if (e.variance() > 0.5) check_against(total, e);
    }
}

TEST("merging with itself, up to 2^42 values") {
    RunningStats s;
    for (double x : {4.0, 7.0, 13.0, 16.0}) s.add(x);
    s.merge(s);
    CHECK_EQ(s.count(), 8);
    CHECK_NEAR(s.mean(), 10.0, 1e-11);
    CHECK_NEAR(s.variance(), 180.0 / 7.0, 2.5e-5);
    for (int i = 1; i < 40; ++i) s.merge(s);
    CHECK_EQ(s.count(), std::uint64_t{1} << 42);
    CHECK_NEAR(s.mean(), 10.0, 1e-11);
    CHECK_NEAR(s.variance(), 22.5, 2.2e-5);
    // An equally large set with another mean: na * nb no longer fits in 64 bits.
    RunningStats t;
    for (double x : {14.0, 17.0, 23.0, 26.0}) t.add(x);
    for (int i = 0; i < 40; ++i) t.merge(t);
    s.merge(t);
    CHECK_NEAR(s.mean(), 15.0, 1.5e-11);
    CHECK_NEAR(s.variance(), 47.5, 4.7e-5);  // 22.5 within each half, 25 between them
}

TEST("EWMA: no values, equal timestamps, and uneven gaps") {
    Ewma e(10);
    CHECK_EQ(e.value(), 0.0);
    e.add(0, 1);
    e.add(10, 3);
    e.add(10, 5);  // weights 0.5, 1, 1
    CHECK_NEAR(e.value(), 3.4, 1e-9);
    e.add(30, 0);  // weights 0.125, 0.25, 0.25, 1
    CHECK_NEAR(e.value(), 1.3076923076923077, 1e-9);
}

TEST("EWMA with real timestamps") {
    const std::int64_t base = 1'700'000'000'000'000'000;
    Ewma e(50);
    e.add(base, 100);
    e.add(base + 30, 101);
    e.add(base + 75, 99);
    e.add(base + 76, 104);
    CHECK_NEAR(e.value(), 101.23707554701917, 1e-7);
}

TEST("EWMA matches the definition on random ticks") {
    std::mt19937_64 rng(3);
    std::uniform_real_distribution<double> px(90, 110);
    for (int round = 0; round < 20; ++round) {
        const double half_life = 100.0 * (round + 1);
        Ewma e(half_life);
        std::vector<std::pair<std::int64_t, double>> seen;
        std::int64_t t = 1'700'000'000'000'000'000;
        for (int i = 0; i < 200; ++i) {
            t += static_cast<std::int64_t>(rng() % 300);
            seen.emplace_back(t, px(rng));
            e.add(seen.back().first, seen.back().second);
            long double num = 0, den = 0;
            for (auto [ti, xi] : seen) {
                const long double w = std::exp2(-static_cast<long double>(t - ti) / half_life);
                num += w * xi;
                den += w;
            }
            const double want = static_cast<double>(num / den);
            CHECK_NEAR(e.value(), want, 1e-9 * want);
        }
    }
}

TEST("EWMA: after a very long gap only the new value counts") {
    Ewma e(1);
    e.add(0, 5);
    e.add(1'700'000'000'000'000'000, 8);
    CHECK_NEAR(e.value(), 8.0, 8e-9);
}

TEST("EWMA rejects bad input and is left unchanged") {
    CHECK_THROWS_AS(Ewma(0), std::invalid_argument);
    CHECK_THROWS_AS(Ewma(-1), std::invalid_argument);
    CHECK_THROWS_AS(Ewma(std::nan("")), std::invalid_argument);
    Ewma e(10);
    e.add(100, 1);
    CHECK_THROWS_AS(e.add(99, 50), std::invalid_argument);
    CHECK_NEAR(e.value(), 1.0, 1e-9);
    e.add(110, 3);
    CHECK_NEAR(e.value(), 7.0 / 3.0, 1e-9);
}

TEST("nothing allocates") {
    const auto before = jh::alloc_count();
    RunningStats a, b;
    Ewma e(1000);
    for (int i = 0; i < 1000; ++i) {
        a.add(i);
        b.add(-i);
        e.add(i, i);
    }
    a.merge(b);
    jh::do_not_optimize(a.variance() + e.value());
    CHECK_EQ(jh::alloc_count() - before, 0);
}
