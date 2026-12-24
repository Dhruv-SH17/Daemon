#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;
namespace {
std::int64_t slow(const V& p, std::int64_t fee, std::size_t i) {  // best from tick i, starting flat
    std::int64_t best = 0;
    for (std::size_t a = i; a < p.size(); ++a)
        for (std::size_t b = a + 1; b < p.size(); ++b)
            if (p[b] - p[a] > fee) best = std::max(best, p[b] - p[a] - fee + slow(p, fee, b));
    return best;
}
}  // namespace

SAMPLE("the examples") {
    CHECK_EQ(best_profit(V{1, 3, 2, 8, 4, 9}, 2), 8);
    CHECK_EQ(best_profit(V{5, 4, 3}, 0), 0);
}

TEST("edges") {
    CHECK_EQ(best_profit(V{}, 1), 0);
    CHECK_EQ(best_profit(V{7}, 0), 0);
    CHECK_EQ(best_profit(V{1, 5}, 4), 0);
    CHECK_EQ(best_profit(V{1, 5}, 5), 0);
    CHECK_EQ(best_profit(V{1, 2, 3, 4}, 1), 2);
}

TEST("random prices match a full search") {
    std::mt19937 rng(29);
    for (int round = 0; round < 2000; ++round) {
        V v(rng() % 9);
        for (auto& x : v) x = static_cast<int>(rng() % 12);
        const std::int64_t fee = static_cast<int>(rng() % 5);
        CHECK_EQ(best_profit(v, fee), slow(v, fee, 0));
    }
}

TEST("200,000 large swings") {
    V v(200'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = i % 2 ? 1'000'000'000'000 : 0;
    CHECK_EQ(best_profit(v, 1), std::int64_t{100'000} * 999'999'999'999);
}
