#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;

SAMPLE("the examples") {
    CHECK_EQ(best_steady(V{2, 1, 5, 6, 2, 3}), 10);
    CHECK_EQ(best_steady(V{2, 2, 2}), 6);
}

TEST("edges") {
    CHECK_EQ(best_steady(V{}), 0);
    CHECK_EQ(best_steady(V{0}), 0);
    CHECK_EQ(best_steady(V{4}), 4);
    CHECK_EQ(best_steady(V{1, 2, 3}), 4);
    CHECK_EQ(best_steady(V{3, 2, 1}), 4);
    CHECK_EQ(best_steady(V{3, 0, 3}), 3);
}

TEST("random depths match a full search") {
    std::mt19937 rng(15);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 12);
        for (auto& x : v) x = static_cast<int>(rng() % 8);
        std::int64_t want = 0;
        for (std::size_t i = 0; i < v.size(); ++i) {
            std::int64_t low = v[i];
            for (std::size_t j = i; j < v.size(); ++j) {
                low = std::min(low, v[j]);
                want = std::max(want, low * static_cast<std::int64_t>(j + 1 - i));
            }
        }
        CHECK_EQ(best_steady(v), want);
    }
}

TEST("200,000 seconds, flat and rising") {
    CHECK_EQ(best_steady(V(200'000, 1'000'000'000'000)), 200'000'000'000'000'000);
    V up(200'000);
    for (std::size_t i = 0; i < up.size(); ++i) up[i] = static_cast<std::int64_t>(i) + 1;
    CHECK_EQ(best_steady(up), std::int64_t{100'000} * 100'001);
}
