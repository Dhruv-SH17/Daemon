#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<Interval>;
namespace {
std::string text(const V& v) {
    std::string s = "{";
    for (std::size_t i = 0; i < v.size() && i < 20; ++i) s += " [" + std::to_string(v[i].start) + ", " + std::to_string(v[i].end) + ")";
    return s + " }";
}
void expect(const V& in, const V& want) {
    const V got = merge_outages(in);
    CHECK_MSG(got == want, "for " + text(in) + ": expected " + text(want) + ", got " + text(got));
}
}  // namespace

SAMPLE("the example") { expect({{5, 8}, {1, 3}, {2, 4}, {8, 9}}, {{1, 4}, {5, 9}}); }

SAMPLE("one outage inside another") { expect({{1, 10}, {2, 3}}, {{1, 10}}); }

TEST("edges") {
    expect({}, {});
    expect({{-5, -1}}, {{-5, -1}});
    expect({{1, 2}, {3, 4}}, {{1, 2}, {3, 4}});
    expect({{1, 2}, {1, 2}, {1, 5}}, {{1, 5}});
}

TEST("random reports match a timeline") {
    std::mt19937 rng(16);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 7);
        bool down[22] = {};
        for (auto& x : v) {
            x.start = static_cast<int>(rng() % 18);
            x.end = x.start + 1 + static_cast<int>(rng() % 3);
            for (auto t = x.start; t < x.end; ++t) down[t] = true;
        }
        V want;
        for (int t = 0; t < 21; ++t) {
            if (!down[t]) continue;
            if (t > 0 && down[t - 1]) want.back().end = t + 1;
            else want.push_back({t, t + 1});
        }
        expect(v, want);
    }
}

TEST("200,000 separate outages, latest first") {
    V v, want;
    for (int i = 0; i < 200'000; ++i) want.push_back({3 * i, 3 * i + 2});
    v.assign(want.rbegin(), want.rend());
    CHECK(merge_outages(v) == want);
}
