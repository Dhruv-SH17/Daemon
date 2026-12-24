#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <random>

using Ints = std::vector<std::int32_t>;

__attribute__((noinline, optimize("no-tree-vectorize"))) static std::int64_t one_at_a_time(const std::int32_t* p, std::size_t n) {
    std::int64_t total = 0;
    for (std::size_t i = 0; i < n; ++i) total += p[i];
    return total;
}

SAMPLE("five values") {
    const Ints v{1, -2, 3, 4, 5};
    CHECK_EQ(sum(v.data(), v.size()), 11);
}

TEST("nothing to add") { CHECK_EQ(sum(nullptr, 0), 0); }

TEST("totals beyond 32 bits, in both directions") {
    const Ints high(100, std::numeric_limits<std::int32_t>::max()), low(100, std::numeric_limits<std::int32_t>::min());
    CHECK_EQ(sum(high.data(), high.size()), 214748364700);
    CHECK_EQ(sum(low.data(), low.size()), -214748364800);
}

TEST("every length and alignment") {
    std::mt19937 rng(1);
    for (std::size_t n = 0; n <= 70; ++n)
        for (std::size_t skip = 0; skip < 8; ++skip) {
            Ints v(skip + n);
            for (auto& x : v) x = static_cast<std::int32_t>(rng());
            CHECK_EQ(sum(v.data() + skip, n), one_at_a_time(v.data() + skip, n));
        }
}

PERF_TEST("at least 1.5 times as fast as one at a time") {
    Ints v(4096);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<std::int32_t>(i * 7919);
    const auto time = [&](auto f) {
        return jh::best_ns(200, [&] {
            for (int r = 0; r < 20; ++r) { jh::clobber(); jh::do_not_optimize(f(v.data(), v.size())); }
        }) / 20 / 4096;
    };
    const double slow = time(one_at_a_time), mine = time(sum);
    jh::metric("one at a time", slow, "ns per value");
    jh::metric("yours", mine, "ns per value");
    CHECK_MSG(slow >= 1.5 * mine, "less than 1.5 times as fast as one at a time");
}
