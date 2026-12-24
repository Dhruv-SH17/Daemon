#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<Venue>;
namespace {
void expect(const V& venues, std::int64_t lots, std::int64_t time) {
    const FillPlan p = fastest_fill(venues, lots);
    CHECK_EQ(p.time, time);
    CHECK_EQ(p.lots.size(), venues.size());
    std::int64_t left = lots;
    for (std::size_t i = 0; i < venues.size(); ++i) {
        const std::int64_t k = p.lots[i];
        CHECK_MSG(k >= 0 && k <= left, "venue " + std::to_string(i) + " has " + std::to_string(k) + " lots, but only " + std::to_string(left) + " are left");
        left -= k;
        CHECK_MSG(k == 0 || venues[i].latency + k * venues[i].per_lot <= time, "venue " + std::to_string(i) + " doesn't finish in time");
    }
    CHECK_MSG(left == 0, std::to_string(left) + " lots weren't sent anywhere");
}
}  // namespace

SAMPLE("the example") { expect({{0, 3}, {4, 1}}, 5, 7); }

SAMPLE("one venue") {
    expect({{10, 5}}, 3, 25);
    expect({{0, 1}}, 1, 1);
}

SAMPLE("a venue that's too far away to help") { expect({{1'000'000, 1}, {0, 2}}, 10, 20); }

TEST("random orders match filling one lot at a time") {
    std::mt19937 rng(53);
    for (int round = 0; round < 3000; ++round) {
        V v(1 + rng() % 5);
        for (auto& x : v) x = {static_cast<int>(rng() % 20), 1 + static_cast<int>(rng() % 6)};
        const std::int64_t lots = 1 + static_cast<int>(rng() % 25);
        std::vector<std::int64_t> done(v.size(), 0);
        std::int64_t time = 0;
        for (std::int64_t i = 0; i < lots; ++i) {  // each lot goes wherever it would finish first
            std::size_t best = 0;
            const auto finish = [&](std::size_t j) { return v[j].latency + (done[j] + 1) * v[j].per_lot; };
            for (std::size_t j = 1; j < v.size(); ++j) if (finish(j) < finish(best)) best = j;
            time = std::max(time, finish(best));
            ++done[best];
        }
        expect(v, lots, time);
    }
}

TEST("the largest single venue") { expect({{1'000'000'000'000'000, 1'000'000}}, 1'000'000'000'000, 1'001'000'000'000'000'000); }

TEST("100,000 equal venues") {
    expect(V(100'000, {7, 1'000'000}), 1'000'000'000'000, 10'000'000'000'007);
    expect(V(100'000, {0, 1}), 1'000'000'000'000, 10'000'000);
}

TEST("one slow venue among 100,000 fast ones") {
    V v(100'000, {1'000'000'000'000'000, 1});
    v[0] = {0, 1'000'000};
    expect(v, 1'000'000'000'000, 1'000'000'000'000'000 + 9'990'100);
}
