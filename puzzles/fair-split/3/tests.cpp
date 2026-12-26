#include "solution.hpp"
#include "harness.hpp"
#include <cstdint>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {
using Shares = std::vector<std::int64_t>;

// Passes fills on, and checks the rules after each one.
struct Day {
    Shares weights;
    std::int64_t total_weight;
    FairSplit order;
    Shares had;
    std::int64_t filled = 0;

    explicit Day(const Shares& w) : weights(w), total_weight(std::accumulate(w.begin(), w.end(), std::int64_t{0})), order(w), had(w.size()) {}

    void fill(std::int64_t shares) {
        const Shares given = order.split(shares);
        CHECK_EQ(given.size(), weights.size());
        filled += shares;
        std::int64_t sum = 0;
        for (std::size_t i = 0; i < weights.size(); ++i) {
            CHECK_MSG(given[i] >= 0, "client " + std::to_string(i) + " was given " + std::to_string(given[i]) + " shares");
            CHECK_MSG(given[i] <= shares, "client " + std::to_string(i) + " was given more than the whole fill");
            sum += given[i];
            had[i] += given[i];
        }
        CHECK_MSG(sum == shares, "the parts of a fill of " + std::to_string(shares) + " add up to " + std::to_string(sum));
        for (std::size_t i = 0; i < weights.size(); ++i) {
            const __int128 out = static_cast<__int128>(had[i]) * total_weight - static_cast<__int128>(filled) * weights[i], limit = 3 * total_weight;
            CHECK_MSG(out < limit && out > -limit, "after " + std::to_string(filled) + " shares, client " + std::to_string(i) + ", with weight " + std::to_string(weights[i]) + " of " + std::to_string(total_weight) + ", has " + std::to_string(had[i]) + ", which is three shares or more from the ideal");
        }
    }
};

Shares one_large(std::size_t small, std::int64_t large) {
    Shares weights(small, 1);
    weights.push_back(large);
    return weights;
}
}

SAMPLE("one share at a time, and nobody is left out") {
    Day day({8, 1, 1});
    for (int i = 0; i < 100; ++i) day.fill(1);
}

SAMPLE("shares never come back") {
    Day day({3, 3, 1});
    for (int i = 0; i < 70; ++i) day.fill(1);
}

SAMPLE("fills of different sizes") {
    Day day({5, 3, 2});
    for (const std::int64_t shares : {10, 1, 0, 7, 2, 2, 100, 3}) day.fill(shares);
}

TEST("nothing to share, or one client") {
    Day two({4, 1}), one({7});
    two.fill(0);
    one.fill(0);
    one.fill(1000);
    one.fill(1);
    CHECK_EQ(one.had, (Shares{1001}));
}

TEST("one large client among many small ones") {
    for (const std::int64_t large : {1, 50, 99, 100, 1000, 9901}) {
        Day day(one_large(99, large));
        for (std::int64_t i = 0; i < day.total_weight + 100; ++i) day.fill(1);
    }
}

TEST("equal clients, and fills that never divide") {
    Day day(Shares(100, 7));
    for (int i = 0; i < 900; ++i) day.fill(101);
    Day three({1, 1, 1});
    for (int i = 0; i < 900; ++i) three.fill(100);
}

TEST("groups of very different sizes") {
    Shares weights;
    for (const auto& [count, weight] : {std::pair{52, 1}, {26, 6}, {1, 3}, {9, 46}, {4, 359}, {3, 2590}}) weights.insert(weights.end(), count, weight);
    Day day(weights);
    for (std::int64_t i = 0; i < day.total_weight; ++i) day.fill(1);
}

TEST("random weights and fills") {
    std::mt19937 rng(12);
    for (int round = 0; round < 250; ++round) {
        Shares weights(1 + rng() % (round % 4 ? 12 : 100));
        const unsigned kind = rng() % 4;
        for (auto& w : weights) w = kind == 0 ? 1 + rng() % 5 : kind == 1 ? 1 + rng() % 100 : kind == 2 ? 1 << rng() % 7 : rng() % 6 ? 1 : 1 + rng() % 500;
        while (std::accumulate(weights.begin(), weights.end(), std::int64_t{0}) > 10'000) weights.pop_back();
        Day day(weights);
        const unsigned largest = 1 + rng() % 40;
        for (int i = 0; i < 400; ++i) day.fill(rng() % 2 ? 1 : rng() % (largest + 1));
    }
}

SAMPLE("a million million shares at once") {
    Day day({5, 3, 2});
    day.fill(1);
    day.fill(1'000'000'000'000);
    day.fill(1);
}

TEST("large fills that each leave a few over") {
    for (const Shares& weights : {Shares{5, 3, 2}, Shares{8, 1, 1}, Shares{3, 3, 1}, one_large(99, 9901)}) {
        Day day(weights);
        for (int i = 0; i < 100; ++i) day.fill(day.total_weight * 100'000'000 + 1);
    }
}

TEST("a year of the largest fills") {
    for (const Shares& weights : {one_large(3, 9997), Shares{4999, 5001}, Shares(100, 97)}) {
        Day day(weights);
        for (int i = 0; i < 100; ++i) day.fill(9'999'999'999'000 / 10 + i % 7);
        for (int i = 0; i < 300; ++i) day.fill(1 + i % 5);
    }
}

TEST("up to 10^15 shares in all") {
    Day day({9990, 7, 2, 1});
    for (int i = 0; i < 1000; ++i) day.fill(i % 2 ? 1'000'000'000'000 : 999'999'999'999 - i);
    CHECK(day.filled > 990'000'000'000'000);
}

TEST("large and small fills together") {
    std::mt19937_64 rng(30);
    for (int round = 0; round < 60; ++round) {
        Shares weights(1 + rng() % (round % 4 ? 10 : 60));
        const unsigned largest = 1 + rng() % 160;
        for (auto& w : weights) w = 1 + static_cast<std::int64_t>(rng() % largest);
        Day day(weights);
        for (int i = 0; i < 40; ++i) day.fill(static_cast<std::int64_t>(rng() % (std::uint64_t{1} << rng() % 40)));
    }
}
