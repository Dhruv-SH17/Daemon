#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;
using W = std::vector<std::size_t>;

SAMPLE("the example") { CHECK_EQ(ticks_until_higher(V{50, 48, 48, 49, 51, 40}), (W{4, 2, 1, 1, 0, 0})); }

SAMPLE("equal prices don't count") {
    CHECK_EQ(ticks_until_higher(V{7, 7, 7}), (W{0, 0, 0}));
    CHECK_EQ(ticks_until_higher(V{}), W{});
}

TEST("random prices match a full search") {
    std::mt19937 rng(13);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 14);
        for (auto& x : v) x = static_cast<int>(rng() % 9) - 4;
        W want(v.size(), 0);
        for (std::size_t i = 0; i < v.size(); ++i)
            for (std::size_t j = i + 1; j < v.size() && !want[i]; ++j)
                if (v[j] > v[i]) want[i] = j - i;
        CHECK_EQ(ticks_until_higher(v), want);
    }
}

TEST("200,000 falling prices, then a spike") {
    constexpr std::size_t n = 200'000;
    V v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = -static_cast<std::int64_t>(i);
    v.back() = 1;
    const W got = ticks_until_higher(v);
    CHECK_EQ(got.size(), n);
    for (std::size_t i = 0; i < n; ++i) CHECK_EQ(got[i], n - 1 - i);
}
