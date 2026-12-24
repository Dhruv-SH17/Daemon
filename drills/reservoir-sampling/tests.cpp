#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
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

static void check_uniform(std::size_t k, int n) {
    std::map<std::vector<int>, double> seen;
    EveryOutcome all;
    do {
        Reservoir<int> r(k, [&](std::size_t m) { return all.below(m); });
        for (int i = 1; i <= n; ++i) {
            const std::size_t before = all.at;
            r.add(i);
            CHECK_MSG(all.at - before <= 1, "add called below more than once");
        }
        std::vector<int> s = r.sample();
        std::sort(s.begin(), s.end());
        CHECK_EQ(s.size(), std::min(k, static_cast<std::size_t>(n)));
        CHECK_MSG(std::adjacent_find(s.begin(), s.end()) == s.end(), "the sample holds an item twice: " + jh::show(s));
        seen[s] += all.weight();
    } while (all.next());
    double sets = 1;
    for (std::size_t i = 0; i < k && k < static_cast<std::size_t>(n); ++i)
        sets = sets * static_cast<double>(static_cast<std::size_t>(n) - i) / static_cast<double>(i + 1);
    for (const auto& [s, p] : seen)
        CHECK_MSG(std::abs(p - 1 / sets) < 1e-9, "after " + std::to_string(n) + " items, the sample " + jh::show(s) +
                  " has probability " + jh::show(p) + ", but it should be " + jh::show(1 / sets));
    CHECK_EQ(seen.size(), static_cast<std::size_t>(std::lround(sets)));
}

SAMPLE("two from three: each pair has probability 1/3") { check_uniform(2, 3); }

SAMPLE("fewer items than k") { check_uniform(4, 2); }

TEST("one item from a stream, at every length") {
    for (int n = 1; n <= 7; ++n) check_uniform(1, n);
}

TEST("larger samples, at every length") {
    for (int n = 1; n <= 7; ++n) check_uniform(3, n);
    for (int n = 2; n <= 6; ++n) check_uniform(2, n);
}

TEST("nothing added yet") {
    Reservoir<int> r(3, [](std::size_t) { return std::size_t{0}; });
    CHECK(r.sample().empty());
}

TEST("move-only items") {
    std::size_t state = 1;
    Reservoir<std::unique_ptr<int>> r(5, [&](std::size_t n) { state = state * 48271 % 2147483647; return state % n; });
    for (int i = 0; i < 100; ++i) r.add(std::make_unique<int>(i));
    CHECK_EQ(r.sample().size(), std::size_t{5});
    for (const auto& p : r.sample()) CHECK(p != nullptr);
}

struct Counted {
    static inline int live = 0;
    Counted() { ++live; }
    Counted(const Counted&) { ++live; }
    Counted(Counted&&) noexcept { ++live; }
    Counted& operator=(const Counted&) = default;
    Counted& operator=(Counted&&) noexcept = default;
    ~Counted() { --live; }
};

TEST("never stores more than k items") {
    std::size_t state = 1;
    Reservoir<Counted> r(10, [&](std::size_t n) { state = state * 48271 % 2147483647; return state % n; });
    for (int i = 0; i < 100'000; ++i) {
        r.add(Counted{});
        CHECK(Counted::live <= 10);
    }
}
