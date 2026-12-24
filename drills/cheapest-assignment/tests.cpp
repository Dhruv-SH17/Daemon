#include "solution.hpp"
#include "harness.hpp"
#include <numeric>
#include <random>
using M = std::vector<std::vector<std::int64_t>>;

SAMPLE("the example") { CHECK_EQ(cheapest(M{{4, 1, 3}, {2, 0, 5}, {3, 2, 2}}), 5); }

SAMPLE("no orders, and one order") {
    CHECK_EQ(cheapest(M{}), 0);
    CHECK_EQ(cheapest(M{{-7}}), -7);
}

TEST("random tables match trying every order") {
    std::mt19937 rng(35);
    for (int round = 0; round < 400; ++round) {
        const std::size_t n = 1 + rng() % 6;
        M m(n, std::vector<std::int64_t>(n));
        for (auto& r : m) for (auto& c : r) c = static_cast<int>(rng() % 30) - 10;
        std::vector<std::size_t> p(n);
        std::iota(p.begin(), p.end(), std::size_t{0});
        std::int64_t want = INT64_MAX;
        do {
            std::int64_t sum = 0;
            for (std::size_t i = 0; i < n; ++i) sum += m[i][p[i]];
            want = std::min(want, sum);
        } while (std::next_permutation(p.begin(), p.end()));
        CHECK_EQ(cheapest(m), want);
    }
}

TEST("16 orders with large costs") {
    M m(16, std::vector<std::int64_t>(16, 1'000'000'000'000));
    CHECK_EQ(cheapest(m), 16'000'000'000'000);
    for (std::size_t i = 0; i < 16; ++i) m[i][(i * 5 + 3) % 16] = -static_cast<std::int64_t>(i);
    CHECK_EQ(cheapest(m), -120);
}
