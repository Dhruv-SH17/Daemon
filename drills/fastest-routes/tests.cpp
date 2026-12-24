#include "solution.hpp"
#include "harness.hpp"
#include <random>
using L = std::vector<Link>;
using R = std::vector<std::int64_t>;

SAMPLE("the example") { CHECK_EQ(fastest_from(4, {{0, 1, 10}, {0, 2, 3}, {2, 1, 4}}, 0), (R{0, 7, 3, -1})); }

SAMPLE("links are one-way") {
    CHECK_EQ(fastest_from(2, {{0, 1, 5}}, 1), (R{-1, 0}));
    CHECK_EQ(fastest_from(1, {{0, 0, 5}}, 0), (R{0}));
}

TEST("random networks match Bellman-Ford") {
    std::mt19937 rng(28);
    for (int round = 0; round < 3000; ++round) {
        const int n = 1 + static_cast<int>(rng() % 7);
        L links(rng() % 16);
        for (auto& l : links) l = {static_cast<int>(rng() % n), static_cast<int>(rng() % n), static_cast<std::int64_t>(rng() % 10)};
        const int source = static_cast<int>(rng() % n);
        R want(static_cast<std::size_t>(n), -1);
        want[source] = 0;
        for (int i = 0; i < n; ++i)
            for (const auto& l : links)
                if (want[l.from] >= 0 && (want[l.to] < 0 || want[l.from] + l.latency < want[l.to])) want[l.to] = want[l.from] + l.latency;
        CHECK_EQ(fastest_from(n, links, source), want);
    }
}

TEST("latencies beyond 32 bits") {
    L links;
    for (int i = 0; i + 1 < 1000; ++i) links.push_back({i, i + 1, 1'000'000'000'000});
    CHECK_EQ(fastest_from(1000, links, 0).back(), 999'000'000'000'000);
}

TEST("100,000 venues") {
    constexpr int n = 100'000;
    L links;
    for (int i = 0; i + 1 < n; ++i) {
        links.push_back({i, i + 1, 2});
        if (i + 2 < n) links.push_back({i, i + 2, 5});
    }
    const R got = fastest_from(n, links, 0);
    for (int i = 0; i < n; ++i) CHECK_EQ(got[static_cast<std::size_t>(i)], 2 * i);
}

TEST("a hub whose best route improves 60,000 times") {
    // Every route into the hub beats the one before, and the hub has 180,000 links out. Look at them once only.
    constexpr int k = 60'000, hub = k + 1, sink = k + 2;
    L links;
    for (int i = 1; i <= k; ++i) {
        links.push_back({0, i, i});
        links.push_back({i, hub, 2 * (k - i)});
    }
    for (int i = 0; i < 180'000; ++i) links.push_back({hub, sink, 1 + i % 5});
    CHECK_EQ(fastest_from(k + 3, links, 0).back(), k + 1);
}
