#include "solution.hpp"
#include "harness.hpp"
#include <random>
using D = std::vector<Dependency>;
namespace {
void check_valid(int n, const D& deps, const std::vector<int>& order) {
    CHECK_EQ(order.size(), n);
    std::vector<int> at(static_cast<std::size_t>(n), -1);
    for (int i = 0; i < n; ++i) {
        const int s = order[static_cast<std::size_t>(i)];
        CHECK_MSG(s >= 0 && s < n && at[static_cast<std::size_t>(s)] == -1, "each service must be listed exactly once");
        at[static_cast<std::size_t>(s)] = i;
    }
    for (const auto& d : deps)
        CHECK_MSG(at[static_cast<std::size_t>(d.before)] < at[static_cast<std::size_t>(d.after)],
                  std::to_string(d.before) + " must start before " + std::to_string(d.after));
}
}  // namespace

SAMPLE("the examples") {
    CHECK_EQ(start_order(3, {{2, 0}, {0, 1}}), (std::vector<int>{2, 0, 1}));
    CHECK_EQ(start_order(2, {{0, 1}, {1, 0}}).size(), 0);
}

SAMPLE("no dependencies, and one listed twice") {
    check_valid(3, {}, start_order(3, {}));
    const D twice{{1, 0}, {1, 0}};
    check_valid(2, twice, start_order(2, twice));
}

TEST("cycles") {
    CHECK_EQ(start_order(1, {{0, 0}}).size(), 0);
    CHECK_EQ(start_order(5, {{0, 1}, {1, 2}, {2, 3}, {3, 1}}).size(), 0);
}

TEST("random graphs") {
    std::mt19937 rng(27);
    for (int round = 0; round < 3000; ++round) {
        const int n = 1 + static_cast<int>(rng() % 7);
        D deps(rng() % 9);
        for (auto& d : deps) d = {static_cast<int>(rng() % n), static_cast<int>(rng() % n)};
        // The longest chain settles within n rounds unless there's a cycle.
        std::vector<int> depth(static_cast<std::size_t>(n), 0);
        bool changed = true;
        for (int i = 0; i <= n && changed; ++i) {
            changed = false;
            for (const auto& d : deps)
                if (depth[d.after] < depth[d.before] + 1) depth[d.after] = depth[d.before] + 1, changed = true;
        }
        const auto order = start_order(n, deps);
        if (changed) CHECK_EQ(order.size(), 0);
        else check_valid(n, deps, order);
    }
}

TEST("a chain of 100,000, last service first") {
    constexpr int n = 100'000;
    D deps;
    for (int i = 1; i < n; ++i) deps.push_back({i, i - 1});
    check_valid(n, deps, start_order(n, deps));
    deps.push_back({0, n - 1});
    CHECK_EQ(start_order(n, deps).size(), 0);
}
