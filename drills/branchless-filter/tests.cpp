#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <random>

using Ints = std::vector<std::int32_t>;

__attribute__((noinline)) static std::size_t with_branch(std::span<const std::int32_t> in, std::int32_t limit, std::int32_t* out) {
    std::size_t kept = 0;
    for (const std::int32_t x : in)
        if (x < limit) out[kept++] = x;
    return kept;
}

static Ints run(const Ints& in, std::int32_t limit) {
    Ints out(in.size());
    const std::size_t n = keep_below(in, limit, out.data());
    CHECK(n <= in.size());
    out.resize(n);
    return out;
}

SAMPLE("keeps the order") {
    CHECK_EQ(run({5, 1, 9, 3}, 5), (Ints{1, 3}));
}

TEST("none, all, and nothing to read") {
    CHECK_EQ(run({}, 5), Ints{});
    CHECK_EQ(run({5, 6, 7}, 5), Ints{});
    CHECK_EQ(run({1, 2, 3}, 5), (Ints{1, 2, 3}));
    CHECK_EQ(run({4}, 5), Ints{4});
    CHECK_EQ(run({std::numeric_limits<std::int32_t>::min(), 0}, std::numeric_limits<std::int32_t>::min() + 1),
             Ints{std::numeric_limits<std::int32_t>::min()});
}

TEST("random data") {
    std::mt19937 rng(1);
    for (int round = 0; round < 500; ++round) {
        Ints in(rng() % 50), want(in.size());
        for (auto& x : in) x = static_cast<std::int32_t>(rng() % 20);
        want.resize(with_branch(in, 10, want.data()));
        CHECK_EQ(run(in, 10), want);
    }
}

PERF_TEST("at least twice as fast on random data") {
    std::mt19937 rng(2);
    Ints in(1 << 18), out(in.size());
    for (auto& x : in) x = static_cast<std::int32_t>(rng() % 1000);
    const double slow = jh::best_ns(15, [&] { jh::do_not_optimize(with_branch(in, 500, out.data())); jh::clobber(); });
    const double mine = jh::best_ns(15, [&] { jh::do_not_optimize(keep_below(in, 500, out.data())); jh::clobber(); });
    jh::metric("with a branch", slow / static_cast<double>(in.size()), "ns per value");
    jh::metric("yours", mine / static_cast<double>(in.size()), "ns per value");
    CHECK_MSG(slow >= 2 * mine, "less than twice as fast as a loop with an if");
}
