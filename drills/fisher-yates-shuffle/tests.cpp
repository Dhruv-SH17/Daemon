#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <map>
#include <memory>
#include <numeric>
#include <string>

// Walks every possible sequence of random results, each with its exact probability.
struct EveryOutcome {
    std::vector<std::pair<std::size_t, std::size_t>> path;  // {result, number of possible results}
    std::size_t at = 0;

    std::size_t below(std::size_t n) {
        CHECK_MSG(n > 0, "below(0) was called, but n must be at least 1");
        CHECK_MSG(at < 64, "below was called too many times");
        if (at == path.size()) path.push_back({0, n});
        return path[at++].first;
    }
    double weight() const {
        double w = 1;
        for (auto [r, n] : path) w /= static_cast<double>(n);
        return w;
    }
    bool next() {
        at = 0;
        while (!path.empty() && path.back().first + 1 == path.back().second) path.pop_back();
        if (path.empty()) return false;
        ++path.back().first;
        return true;
    }
};

static void check_uniform(int n) {
    std::map<std::vector<int>, double> seen;
    double orders = 1;
    for (int i = 2; i <= n; ++i) orders *= i;
    EveryOutcome all;
    do {
        std::vector<int> v(static_cast<std::size_t>(n));
        std::iota(v.begin(), v.end(), 1);
        shuffle_in_place(v, [&](std::size_t k) { return all.below(k); });
        CHECK_MSG(all.at <= static_cast<std::size_t>(n), "below was called more than v.size() times");
        seen[v] += all.weight();
    } while (all.next());
    std::vector<int> order(static_cast<std::size_t>(n));
    std::iota(order.begin(), order.end(), 1);
    do {
        const double p = seen[order];
        CHECK_MSG(std::abs(p - 1 / orders) < 1e-9, "the order " + jh::show(order) + " has probability " +
                  jh::show(p) + ", but it should be " + jh::show(1 / orders));
    } while (std::next_permutation(order.begin(), order.end()));
}

SAMPLE("three elements: each order has probability 1/6") { check_uniform(3); }

TEST("two, four and five elements") {
    check_uniform(2);
    check_uniform(4);
    check_uniform(5);
}

TEST("empty and single-element vectors") {
    std::vector<int> none, one{7};
    shuffle_in_place(none, [](std::size_t n) { CHECK(n > 0); return std::size_t{0}; });
    shuffle_in_place(one, [](std::size_t n) { CHECK(n > 0); return std::size_t{0}; });
    CHECK(none.empty());
    CHECK_EQ(one, std::vector<int>{7});
}

TEST("move-only elements") {
    std::vector<std::unique_ptr<int>> v;
    for (int i = 0; i < 20; ++i) v.push_back(std::make_unique<int>(i));
    std::size_t state = 1;
    shuffle_in_place(v, [&](std::size_t n) { state = state * 48271 % 2147483647; return state % n; });
    std::vector<int> got;
    for (auto& p : v) { CHECK(p != nullptr); got.push_back(*p); }
    std::sort(got.begin(), got.end());
    for (int i = 0; i < 20; ++i) CHECK_EQ(got[static_cast<std::size_t>(i)], i);
}

TEST("a large vector keeps all its elements") {
    std::vector<int> v(200'000), sorted;
    std::iota(v.begin(), v.end(), 0);
    sorted = v;
    std::size_t state = 1, calls = 0;
    shuffle_in_place(v, [&](std::size_t n) { ++calls; state = state * 48271 % 2147483647; return state % n; });
    CHECK(calls <= v.size());
    CHECK(v != sorted);
    std::sort(v.begin(), v.end());
    CHECK(v == sorted);
}
