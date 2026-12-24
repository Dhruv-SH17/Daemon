#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;

SAMPLE("the examples") {
    CHECK_EQ(count_stretches(V{3, -3, 3}, 0), 2);
    CHECK_EQ(count_stretches(V{3, -3, 3}, 3), 3);
    CHECK_EQ(count_stretches(V{}, 0), 0);
}

TEST("single fills") {
    CHECK_EQ(count_stretches(V{5}, 5), 1);
    CHECK_EQ(count_stretches(V{5}, 0), 0);
    CHECK_EQ(count_stretches(V{0}, 0), 1);
}

TEST("random fills match a full search") {
    std::mt19937 rng(2);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 12);
        for (auto& x : v) x = static_cast<int>(rng() % 9) - 4;
        const std::int64_t target = static_cast<int>(rng() % 9) - 4;
        std::int64_t want = 0;
        for (std::size_t i = 0; i < v.size(); ++i) {
            std::int64_t sum = 0;
            for (std::size_t j = i; j < v.size(); ++j) want += (sum += v[j]) == target;
        }
        CHECK_EQ(count_stretches(v, target), want);
    }
}

TEST("200,000 zeros give a count that doesn't fit in 32 bits") {
    CHECK_EQ(count_stretches(V(200'000, 0), 0), 20'000'100'000);
}

TEST("large sums, all different") {
    CHECK_EQ(count_stretches(V(200'000, 1'000'000'000), 100'000'000'000'000), 100'001);
}
