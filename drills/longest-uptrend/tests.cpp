#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;

SAMPLE("the examples") {
    CHECK_EQ(longest_uptrend(V{10, 9, 2, 5, 3, 7, 101, 18}), 4);
    CHECK_EQ(longest_uptrend(V{7, 7, 7}), 1);
}

TEST("edges") {
    CHECK_EQ(longest_uptrend(V{}), 0);
    CHECK_EQ(longest_uptrend(V{-5}), 1);
    CHECK_EQ(longest_uptrend(V{3, 2, 1}), 1);
}

TEST("random prices match the O(n^2) method") {
    std::mt19937 rng(31);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 16);
        for (auto& x : v) x = static_cast<int>(rng() % 12) - 6;
        std::vector<std::size_t> len(v.size(), 1);
        std::size_t want = 0;
        for (std::size_t i = 0; i < v.size(); ++i) {
            for (std::size_t j = 0; j < i; ++j) if (v[j] < v[i]) len[i] = std::max(len[i], len[j] + 1);
            want = std::max(want, len[i]);
        }
        CHECK_EQ(longest_uptrend(v), want);
    }
}

TEST("200,000 prices") {
    V v(200'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<std::int64_t>(i);
    CHECK_EQ(longest_uptrend(v), 200'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<std::int64_t>(i / 1000 * 1000 + 999 - i % 1000);  // 200 falling blocks
    CHECK_EQ(longest_uptrend(v), 200);
}
