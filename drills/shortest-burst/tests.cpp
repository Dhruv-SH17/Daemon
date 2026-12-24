#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;

SAMPLE("the examples") {
    CHECK_EQ(shortest_burst(V{2, 3, 1, 2, 4, 3}, 7), 2);
    CHECK_EQ(shortest_burst(V{1, 1, 1, 9}, 9), 1);
    CHECK_EQ(shortest_burst(V{1, 1}, 5), 0);
}

TEST("edges") {
    CHECK_EQ(shortest_burst(V{}, 1), 0);
    CHECK_EQ(shortest_burst(V{5}, 5), 1);
    CHECK_EQ(shortest_burst(V{0, 0, 0}, 1), 0);
    CHECK_EQ(shortest_burst(V{1, 2, 3}, 6), 3);
}

TEST("sums beyond 32 bits") {
    CHECK_EQ(shortest_burst(V(200'000, 1'000'000'000), 150'000'000'000'000), 150'000);
}

TEST("random sizes match a full search") {
    std::mt19937 rng(7);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 12);
        for (auto& x : v) x = static_cast<int>(rng() % 10);
        const std::int64_t target = 1 + static_cast<int>(rng() % 30);
        std::size_t want = 0;
        for (std::size_t i = 0; i < v.size(); ++i) {
            std::int64_t sum = 0;
            for (std::size_t j = i; j < v.size(); ++j)
                if ((sum += v[j]) >= target && (want == 0 || j + 1 - i < want)) want = j + 1 - i;
        }
        CHECK_EQ(shortest_burst(v, target), want);
    }
}
