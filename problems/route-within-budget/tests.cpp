#include "solution.hpp"
#include "harness.hpp"
#include <random>
using L = std::vector<Link>;
using R = std::optional<Route>;
namespace {
std::string text(const R& r) { return r ? "{" + std::to_string(r->latency) + ", " + std::to_string(r->fee) + "}" : "nullopt"; }
void expect(int n, const L& links, int source, int target, int budget, const R& want) {
    const R got = best_route(n, links, source, target, budget);
    CHECK_MSG(got == want, "with a budget of " + std::to_string(budget) + ": expected " + text(want) + ", got " + text(got));
}
}  // namespace

SAMPLE("the example") {
    const L links = {{0, 1, 4, 80}, {0, 1, 9, 10}, {1, 2, 5, 60}};
    expect(3, links, 0, 2, 200, Route{9, 140});
    expect(3, links, 0, 2, 100, Route{14, 70});
    expect(3, links, 0, 2, 50, std::nullopt);
}

SAMPLE("already there, and links are one-way") {
    expect(2, {{0, 1, 5, 5}}, 0, 0, 0, Route{0, 0});
    expect(2, {{0, 1, 5, 5}}, 1, 0, 200, std::nullopt);
}

TEST("equal latencies are settled by fee") {
    expect(4, {{0, 1, 5, 9}, {1, 3, 5, 9}, {0, 2, 6, 3}, {2, 3, 4, 3}, {0, 3, 10, 8}}, 0, 3, 100, Route{10, 6});
    expect(3, {{0, 1, 0, 4}, {0, 1, 0, 2}, {1, 2, 0, 0}}, 0, 2, 4, Route{0, 2});
}

TEST("free links, zero latencies and loops") {
    expect(3, {{0, 1, 0, 0}, {1, 0, 0, 0}, {1, 1, 0, 0}, {1, 2, 7, 0}}, 0, 2, 0, Route{7, 0});
    expect(2, {{0, 1, 1, 1'000'000'000}, {0, 1, 3, 1}}, 0, 1, 200, Route{3, 1});
}

TEST("random networks match a table over every fee") {
    std::mt19937 rng(59);
    for (int round = 0; round < 3000; ++round) {
        const int n = 1 + static_cast<int>(rng() % 6), budget = static_cast<int>(rng() % 12);
        L links(rng() % 14);
        for (auto& l : links) l = {static_cast<int>(rng() % n), static_cast<int>(rng() % n), static_cast<std::int64_t>(rng() % 8), static_cast<int>(rng() % 6)};
        const int source = static_cast<int>(rng() % n), target = static_cast<int>(rng() % n);
        std::vector<std::vector<std::int64_t>> d(n, std::vector<std::int64_t>(budget + 1, -1));  // by exact fee
        d[source][0] = 0;
        for (bool changed = true; changed;) {
            changed = false;
            for (const auto& l : links)
                for (int f = 0; f + l.fee <= budget; ++f) {
                    if (d[l.from][f] < 0) continue;
                    auto& to = d[l.to][f + l.fee];
                    if (to < 0 || d[l.from][f] + l.latency < to) to = d[l.from][f] + l.latency, changed = true;
                }
        }
        R want;
        for (int f = 0; f <= budget; ++f)
            if (d[target][f] >= 0 && (!want || d[target][f] < want->latency)) want = Route{d[target][f], f};
        expect(n, links, source, target, budget, want);
    }
}

TEST("30 steps with a choice at each") {
    // Every one of the 2^30 routes has a different latency.
    L links;
    for (int i = 0; i < 30; ++i) {
        links.push_back({i, i + 1, std::int64_t{1} << i, 1});
        links.push_back({i, i + 1, 0, 2});
    }
    expect(31, links, 0, 30, 60, Route{0, 60});
    expect(31, links, 0, 30, 30, Route{(std::int64_t{1} << 30) - 1, 30});
    expect(31, links, 0, 30, 45, Route{(std::int64_t{1} << 15) - 1, 45});
    expect(31, links, 0, 30, 29, std::nullopt);
}

TEST("1,000 sites, 10,000 links and a budget of 200") {
    std::mt19937 rng(60);
    constexpr int n = 1000;
    L links;
    for (int i = 0; i + 1 < n; ++i) links.push_back({i, i + 1, 1'000'000'000'000, 0});
    while (links.size() < 10'000) {
        const int a = static_cast<int>(rng() % (n - 6));
        links.push_back({a, a + 1 + static_cast<int>(rng() % 5), 1000 + static_cast<int>(rng() % 100'000), 1 + static_cast<int>(rng() % 3)});
    }
    std::vector<std::vector<std::int64_t>> d(n, std::vector<std::int64_t>(201, -1));
    d[0][0] = 0;
    std::sort(links.begin(), links.end(), [](const Link& a, const Link& b) { return a.from < b.from; });  // every link goes forwards
    for (const auto& l : links)
        for (int f = 0; f + l.fee <= 200; ++f) {
            if (d[l.from][f] < 0) continue;
            auto& to = d[l.to][f + l.fee];
            if (to < 0 || d[l.from][f] + l.latency < to) to = d[l.from][f] + l.latency;
        }
    Route want{INT64_MAX, 0};
    for (int f = 0; f <= 200; ++f) if (d[n - 1][f] >= 0 && d[n - 1][f] < want.latency) want = {d[n - 1][f], f};
    std::shuffle(links.begin(), links.end(), rng);
    expect(n, links, 0, n - 1, 200, want);
}
