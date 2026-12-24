#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>
using T = std::vector<std::int64_t>;
using D = std::vector<Dependency>;
namespace {
void expect(const T& duration, const D& deps, std::int64_t finish, const T& start) {
    const Schedule s = plan(duration, deps);
    CHECK_EQ(s.finish, finish);
    CHECK_EQ(s.start, start);
    if (duration.empty()) {
        CHECK_EQ(s.critical.size(), 0);
        return;
    }
    CHECK_MSG(!s.critical.empty(), "critical is empty");
    std::set<std::pair<int, int>> known;
    for (const auto& d : deps) known.insert({d.before, d.after});
    std::int64_t clock = 0;
    for (std::size_t k = 0; k < s.critical.size(); ++k) {
        const int i = s.critical[k];
        CHECK_MSG(i >= 0 && static_cast<std::size_t>(i) < duration.size(), "critical has a stage that doesn't exist");
        if (k > 0) CHECK_MSG(known.contains({s.critical[k - 1], i}), "critical goes from " + std::to_string(s.critical[k - 1]) + " to " + std::to_string(i) + ", which isn't a dependency");
        CHECK_MSG(start[static_cast<std::size_t>(i)] == clock, "in critical, stage " + std::to_string(i) + " doesn't start when the one before it ends");
        clock += duration[static_cast<std::size_t>(i)];
    }
    CHECK_MSG(clock == finish, "critical ends at " + std::to_string(clock) + ", not at " + std::to_string(finish));
}
}  // namespace

SAMPLE("the example") { expect({5, 3, 7, 2}, {{0, 1}, {0, 2}, {1, 3}, {2, 3}}, 14, {0, 5, 5, 12}); }

SAMPLE("independent stages run together") { expect({4, 9, 1}, {}, 9, {0, 0, 0}); }

SAMPLE("a cycle") {
    CHECK_THROWS_AS(plan({1, 1}, {{0, 1}, {1, 0}}), std::invalid_argument);
    CHECK_THROWS_AS(plan({1}, {{0, 0}}), std::invalid_argument);
}

TEST("no stages, instant stages and repeats") {
    expect({}, {}, 0, {});
    expect({0}, {}, 0, {0});
    expect({0, 0, 3}, {{0, 1}, {1, 2}, {0, 1}}, 3, {0, 0, 0});
}

TEST("a cycle behind stages that can run") {
    CHECK_THROWS_AS(plan({1, 1, 1, 1}, {{0, 1}, {1, 2}, {2, 3}, {3, 1}}), std::invalid_argument);
}

TEST("random graphs match repeated relaxation") {
    std::mt19937 rng(55);
    for (int round = 0; round < 3000; ++round) {
        const std::size_t n = 1 + rng() % 7;
        T duration(n);
        for (auto& d : duration) d = static_cast<int>(rng() % 6);
        std::vector<int> label(n);
        for (std::size_t i = 0; i < n; ++i) label[i] = static_cast<int>(i);
        std::shuffle(label.begin(), label.end(), rng);
        D deps;
        for (std::size_t a = 0; a < n; ++a)
            for (std::size_t b = a + 1; b < n; ++b) if (rng() % 3 == 0) deps.push_back({label[a], label[b]});
        std::shuffle(deps.begin(), deps.end(), rng);
        T start(n, 0);
        for (std::size_t i = 0; i < n; ++i)
            for (const auto& d : deps) start[d.after] = std::max(start[d.after], start[d.before] + duration[d.before]);
        std::int64_t finish = 0;
        for (std::size_t i = 0; i < n; ++i) finish = std::max(finish, start[i] + duration[i]);
        expect(duration, deps, finish, start);
    }
}

TEST("a chain of 200,000 stages, last one first") {
    constexpr int n = 200'000;
    D deps;
    T start(n);
    for (int i = 0; i + 1 < n; ++i) deps.push_back({i + 1, i});
    for (int i = 0; i < n; ++i) start[static_cast<std::size_t>(i)] = std::int64_t{1'000'000'000} * (n - 1 - i);
    expect(T(n, 1'000'000'000), deps, std::int64_t{1'000'000'000} * n, start);
}

TEST("50,000 diamonds with 2^50,000 routes") {
    constexpr int stages = 50'000;
    D deps;
    T duration, start;
    std::int64_t t = 0;
    for (int d = 0; d < stages; ++d) {  // 3d -> 3d + 1 and 3d + 2 -> 3d + 3
        duration.insert(duration.end(), {1, 2, 3});
        start.insert(start.end(), {t, t + 1, t + 1});
        deps.push_back({3 * d, 3 * d + 1}), deps.push_back({3 * d, 3 * d + 2});
        deps.push_back({3 * d + 1, 3 * d + 3}), deps.push_back({3 * d + 2, 3 * d + 3});
        t += 4;
    }
    duration.push_back(1), start.push_back(t);
    expect(duration, deps, t + 1, start);
}
