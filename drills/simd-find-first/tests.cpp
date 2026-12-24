#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <random>

using Ints = std::vector<std::int32_t>;

__attribute__((noinline, optimize("no-tree-vectorize"))) static std::size_t one_at_a_time(const std::int32_t* p, std::size_t n, std::int32_t limit) {
    for (std::size_t i = 0; i < n; ++i)
        if (p[i] > limit) return i;
    return n;
}

SAMPLE("found, and not found") {
    const Ints p{100, 99, 103, 101, 104};
    CHECK_EQ(first_above(p.data(), p.size(), 101), 2u);
    CHECK_EQ(first_above(p.data(), p.size(), 200), 5u);
}

SAMPLE("two matches in one block of eight") {
    const Ints p{1, 1, 1, 9, 1, 1, 9, 1};
    CHECK_EQ(first_above(p.data(), p.size(), 5), 3u);
}

TEST("extreme values") {
    constexpr std::int32_t lo = std::numeric_limits<std::int32_t>::min(), hi = std::numeric_limits<std::int32_t>::max();
    CHECK_EQ(first_above(nullptr, 0, 0), 0u);
    const Ints p{lo, lo, lo, -1, lo, lo, lo, lo, hi};
    CHECK_EQ(first_above(p.data(), p.size(), lo), 3u);
    CHECK_EQ(first_above(p.data(), p.size(), 0), 8u);
    CHECK_EQ(first_above(p.data(), p.size(), hi), 9u);
}

TEST("every length, alignment and position") {
    std::mt19937 rng(1);
    for (std::size_t n = 0; n <= 60; ++n)
        for (std::size_t skip = 0; skip < 8; ++skip)
            for (int round = 0; round < 5; ++round) {
                Ints v(skip + n);
                for (auto& x : v) x = static_cast<std::int32_t>(rng() % 40) - 20;
                const std::int32_t limit = 19 - round * 2;
                CHECK_EQ(first_above(v.data() + skip, n, limit), one_at_a_time(v.data() + skip, n, limit));
            }
}

PERF_TEST("at least twice as fast as one at a time") {
    Ints v(4096);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<std::int32_t>(i % 100);
    v[4090] = 1000;
    const auto time = [&](auto f) {
        return jh::best_ns(200, [&] {
            for (int r = 0; r < 20; ++r) { jh::clobber(); jh::do_not_optimize(f(v.data(), v.size(), 500)); }
        }) / 20 / 4096;
    };
    const double slow = time(one_at_a_time), mine = time(first_above);
    jh::metric("one at a time", slow, "ns per price");
    jh::metric("yours", mine, "ns per price");
    CHECK_MSG(slow >= 2 * mine, "less than twice as fast as one at a time");
}
