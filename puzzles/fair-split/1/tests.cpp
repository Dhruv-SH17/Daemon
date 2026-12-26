#include "solution.hpp"
#include "harness.hpp"
#include <cstdint>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace {
using Shares = std::vector<std::int64_t>;

void check_one_fill(const Shares& weights, std::int64_t shares) {
    FairSplit order(weights);
    const Shares given = order.split(shares);
    CHECK_EQ(given.size(), weights.size());
    const std::int64_t total = std::accumulate(weights.begin(), weights.end(), std::int64_t{0});
    std::int64_t sum = 0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        CHECK_MSG(given[i] >= 0, "client " + std::to_string(i) + " got " + std::to_string(given[i]) + " shares");
        sum += given[i];
    }
    CHECK_MSG(sum == shares, "the parts of a fill of " + std::to_string(shares) + " add up to " + std::to_string(sum));
    for (std::size_t i = 0; i < weights.size(); ++i) {
        const std::int64_t out = given[i] * total - shares * weights[i];
        CHECK_MSG(out < total && out > -total, "client " + std::to_string(i) + ", with weight " + std::to_string(weights[i]) + " of " + std::to_string(total) + ", got " + std::to_string(given[i]) + " of " + std::to_string(shares) + ", which is a whole share or more from the ideal");
    }
}
}

SAMPLE("the example") {
    FairSplit order({5, 3, 2});
    CHECK_EQ(order.split(10), (Shares{5, 3, 2}));
}

SAMPLE("three equal clients") {
    check_one_fill({1, 1, 1}, 10);
    check_one_fill({1, 1, 1}, 11);
}

TEST("nothing to share, or one client") {
    CHECK_EQ(FairSplit({4, 1}).split(0), (Shares{0, 0}));
    CHECK_EQ(FairSplit({7}).split(1'000'000), (Shares{1'000'000}));
    CHECK_EQ(FairSplit({7}).split(0), (Shares{0}));
}

TEST("a whole ideal is given exactly") {
    CHECK_EQ(FairSplit({1, 2, 3, 4}).split(1'000'000), (Shares{100'000, 200'000, 300'000, 400'000}));
    CHECK_EQ(FairSplit({6, 3, 3}).split(4), (Shares{2, 1, 1}));
}

TEST("many leftovers") {
    check_one_fill(Shares(100, 1), 99);
    check_one_fill(Shares(100, 1), 199);
    Shares one_large(100, 1);
    one_large[40] = 9901;
    check_one_fill(one_large, 1);
    check_one_fill(one_large, 5000);
    check_one_fill(one_large, 999'999);
}

TEST("random weights and sizes") {
    std::mt19937 rng(2);
    for (int round = 0; round < 5000; ++round) {
        Shares weights(1 + rng() % 100);
        const unsigned largest = 1 + rng() % 100;
        for (auto& w : weights) w = 1 + rng() % largest;
        check_one_fill(weights, rng() % (rng() % 2 ? 1'000'001 : 300));
    }
}
