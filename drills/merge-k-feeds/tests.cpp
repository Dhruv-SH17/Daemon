#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>
using F = std::vector<std::vector<Msg>>;
namespace {
std::vector<int> ids(const std::vector<Msg>& v) {
    std::vector<int> r;
    for (const auto& m : v) r.push_back(m.id);
    return r;
}
std::vector<Msg> reference(const F& feeds) {
    std::vector<Msg> all;
    for (const auto& f : feeds) all.insert(all.end(), f.begin(), f.end());
    std::stable_sort(all.begin(), all.end(), [](const Msg& a, const Msg& b) { return a.ts < b.ts; });
    return all;
}
}  // namespace

SAMPLE("the example") { CHECK_EQ(ids(merge_feeds(F{{{1, 10}, {4, 11}}, {{1, 20}, {2, 21}}})), (std::vector<int>{10, 20, 21, 11})); }

SAMPLE("nothing to merge") {
    CHECK_EQ(merge_feeds(F{}).size(), 0);
    CHECK_EQ(merge_feeds(F{{}, {}}).size(), 0);
}

TEST("equal timestamps follow the feed order") {
    CHECK_EQ(ids(merge_feeds(F{{{5, 1}, {5, 2}}, {{5, 3}}, {{4, 4}, {5, 5}}})), (std::vector<int>{4, 1, 2, 3, 5}));
}

TEST("random feeds match a stable sort") {
    std::mt19937 rng(18);
    for (int round = 0; round < 2000; ++round) {
        F feeds(rng() % 6);
        int id = 0;
        for (auto& f : feeds) {
            std::int64_t ts = static_cast<int>(rng() % 4) - 2;
            for (auto n = rng() % 5; n > 0; --n) f.push_back({ts += rng() % 3, id++});
        }
        CHECK_EQ(ids(merge_feeds(feeds)), ids(reference(feeds)));
    }
}

TEST("20,000 feeds of 20 messages") {
    std::mt19937 rng(19);
    F feeds(20'000);
    int id = 0;
    for (auto& f : feeds) {
        std::int64_t ts = 0;
        for (int i = 0; i < 20; ++i) f.push_back({ts += rng() % 1000, id++});
    }
    CHECK(merge_feeds(feeds) == reference(feeds));
}
