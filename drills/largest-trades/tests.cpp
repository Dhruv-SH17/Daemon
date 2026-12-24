#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;

SAMPLE("the example") {
    LargestTrades t(2);
    for (int v : {5, 9, 7}) t.add(v);
    CHECK_EQ(t.top(), (V{9, 7}));
}

SAMPLE("fewer trades than k, and k of 0") {
    LargestTrades t(5), none(0);
    CHECK_EQ(t.top(), V{});
    t.add(3), t.add(3), none.add(3);
    CHECK_EQ(t.top(), (V{3, 3}));
    CHECK_EQ(none.top(), V{});
}

TEST("random streams match a full sort") {
    std::mt19937 rng(20);
    for (int round = 0; round < 500; ++round) {
        const std::size_t k = rng() % 6;
        LargestTrades t(k);
        V all;
        for (int i = 0; i < 25; ++i) {
            all.push_back(static_cast<int>(rng() % 40) - 20);
            t.add(all.back());
            V want = all;
            std::sort(want.begin(), want.end(), std::greater<>{});
            want.resize(std::min(k, want.size()));
            CHECK_EQ(t.top(), want);
        }
    }
}

TEST("300,000 trades, asking for the top 10 every 100") {
    LargestTrades t(10);
    for (int i = 1; i <= 300'000; ++i) {
        t.add(i);
        if (i % 100 == 0) CHECK_EQ(t.top().front(), i);
    }
}
