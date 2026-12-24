#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;

SAMPLE("the examples") {
    CHECK_EQ(slowest_rate(V{3, 6, 7, 11}, 8), 4);
    CHECK_EQ(slowest_rate(V{10}, 3), 4);
}

TEST("edges") {
    CHECK_EQ(slowest_rate(V{1}, 1), 1);
    CHECK_EQ(slowest_rate(V{5, 9, 2}, 3), 9);
    CHECK_EQ(slowest_rate(V{5, 5}, 1'000'000), 1);
}

TEST("random backlogs match trying every rate") {
    std::mt19937 rng(11);
    for (int round = 0; round < 3000; ++round) {
        V v(1 + rng() % 6);
        for (auto& x : v) x = 1 + static_cast<int>(rng() % 40);
        const std::int64_t ticks = std::ssize(v) + static_cast<int>(rng() % 30);
        std::int64_t rate = 1;
        for (;; ++rate) {
            std::int64_t used = 0;
            for (auto x : v) used += x / rate + (x % rate != 0);
            if (used <= ticks) break;
        }
        CHECK_EQ(slowest_rate(v, ticks), rate);
    }
}

TEST("50,000 huge queues") {
    CHECK_EQ(slowest_rate(V(50'000, 1'000'000'000'000), 50'000), 1'000'000'000'000);
    CHECK_EQ(slowest_rate(V(50'000, 1'000'000'000'000), 100'000), 500'000'000'000);
    CHECK_EQ(slowest_rate(V(50'000, 999'999'999'999), 100'000), 500'000'000'000);
}
