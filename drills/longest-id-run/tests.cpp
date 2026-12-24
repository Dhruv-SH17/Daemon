#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>
using V = std::vector<std::uint64_t>;
constexpr std::uint64_t kBig = ~std::uint64_t{0};

SAMPLE("the example") { CHECK_EQ(longest_run(V{9, 4, 7, 8, 100, 8}), 3); }

SAMPLE("an empty list and one ID") {
    CHECK_EQ(longest_run(V{}), 0);
    CHECK_EQ(longest_run(V{42}), 1);
}

TEST("runs don't wrap round") {
    CHECK_EQ(longest_run(V{0, kBig}), 1);
    CHECK_EQ(longest_run(V{1, 0, kBig, kBig - 1, kBig - 2}), 3);
}

TEST("random IDs match a sorted reference") {
    std::mt19937 rng(4);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 20);
        for (auto& x : v) x = rng() % 25;
        const std::set<std::uint64_t> s(v.begin(), v.end());
        std::size_t want = 0, run = 0;
        for (std::uint64_t i = 0; i < 26; ++i) want = std::max(want, run = s.contains(i) ? run + 1 : 0);
        CHECK_EQ(longest_run(v), want);
    }
}

TEST("one run of 200,000, shuffled") {
    V v(200'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = i + 5;
    std::shuffle(v.begin(), v.end(), std::mt19937(5));
    CHECK_EQ(longest_run(v), 200'000);
}
