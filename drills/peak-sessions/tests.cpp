#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<Session>;
namespace {
void expect(const V& v, Peak want) {
    const Peak got = peak_sessions(v);
    CHECK_EQ(got.count, want.count);
    CHECK_EQ(got.time, want.time);
}
}  // namespace

SAMPLE("the examples") {
    expect({{1, 5}, {2, 6}, {5, 8}}, {2, 2});
    expect({{1, 5}, {5, 8}}, {1, 1});
}

SAMPLE("no sessions") { expect({}, {0, 0}); }

TEST("identical and negative times") {
    expect({{-3, 2}, {-3, 2}, {-3, 1}}, {3, -3});
    expect({{-1'000'000'000'000'000'000, 1'000'000'000'000'000'000}, {7, 8}}, {2, 7});
}

TEST("random sessions match a timeline") {
    std::mt19937 rng(17);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 8);
        for (auto& s : v) {
            s.start = static_cast<int>(rng() % 12);
            s.end = s.start + 1 + static_cast<int>(rng() % 6);
        }
        Peak want{0, 0};
        for (int t = 0; t < 20; ++t) {
            int open = 0;
            for (const auto& s : v) open += s.start <= t && t < s.end;
            if (open > want.count) want = {open, t};
        }
        expect(v, want);
    }
}

TEST("200,000 sessions, all open together") {
    V v;
    for (int i = 0; i < 200'000; ++i) v.push_back({i, 1'000'000 + i});
    expect(v, {200'000, 199'999});
}
