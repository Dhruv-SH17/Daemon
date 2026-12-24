#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<Window>;
namespace {
void expect(const V& v, std::int64_t gap, std::int64_t want) {
    const Plan p = best_plan(v, gap);
    CHECK_EQ(p.profit, want);
    std::int64_t sum = 0;
    for (std::size_t i = 0; i < p.chosen.size(); ++i) {
        CHECK_MSG(p.chosen[i] < v.size(), "chosen has an index past the end");
        sum += v[p.chosen[i]].profit;
        if (i > 0) CHECK_MSG(v[p.chosen[i]].start >= v[p.chosen[i - 1]].end + gap,
                             "window " + std::to_string(p.chosen[i]) + " starts too soon after window " + std::to_string(p.chosen[i - 1]));
    }
    CHECK_MSG(sum == want, "the chosen windows add up to " + std::to_string(sum) + ", not " + std::to_string(want));
}
}  // namespace

SAMPLE("touching windows are fine with no gap") { expect({{0, 10, 50}, {5, 15, 80}, {15, 20, 40}}, 0, 120); }

SAMPLE("a gap rules one out") { expect({{0, 10, 50}, {5, 15, 80}, {15, 20, 40}}, 5, 90); }

SAMPLE("no windows, and one window") {
    expect({}, 3, 0);
    expect({{4, 5, 7}}, 1'000, 7);
}

TEST("one long window against several short ones") {
    expect({{0, 100, 10}, {0, 10, 4}, {10, 20, 4}, {20, 30, 4}}, 0, 12);
    expect({{0, 100, 13}, {0, 10, 4}, {10, 20, 4}, {20, 30, 4}}, 0, 13);
}

TEST("identical windows") { expect({{1, 2, 5}, {1, 2, 5}, {1, 2, 5}}, 0, 5); }

TEST("extreme times") {
    constexpr std::int64_t big = 1'000'000'000'000'000'000;
    expect({{0, 1, 5}, {big - 1, big, 6}}, big, 6);
    expect({{0, 1, 5}, {big - 1, big, 6}}, big - 2, 11);
}

TEST("random windows match trying every subset") {
    std::mt19937 rng(51);
    for (int round = 0; round < 1500; ++round) {
        V v(rng() % 9);
        for (auto& w : v) {
            w.start = static_cast<int>(rng() % 20);
            w.end = w.start + 1 + static_cast<int>(rng() % 8);
            w.profit = 1 + static_cast<int>(rng() % 20);
        }
        const std::int64_t gap = static_cast<int>(rng() % 4);
        std::int64_t want = 0;
        for (unsigned set = 0; set < 1u << v.size(); ++set) {
            std::int64_t sum = 0;
            bool ok = true;
            for (std::size_t a = 0; a < v.size(); ++a) {
                if (!(set >> a & 1)) continue;
                sum += v[a].profit;
                for (std::size_t b = 0; b < a; ++b)
                    if (set >> b & 1) ok = ok && (v[a].start >= v[b].end + gap || v[b].start >= v[a].end + gap);
            }
            if (ok) want = std::max(want, sum);
        }
        expect(v, gap, want);
    }
}

TEST("200,000 windows that all overlap") {
    V v;
    for (int i = 0; i < 200'000; ++i) v.push_back({i, 1'000'000 + i, 1 + i % 1000});
    expect(v, 0, 1000);
}

TEST("200,000 windows in a chain, last first") {
    V v;
    for (int i = 200'000; i-- > 0;) v.push_back({10 * i, 10 * i + 9, 1'000'000'000'000});
    expect(v, 1, 200'000'000'000'000'000);
    expect(v, 2, 100'000'000'000'000'000);
}
