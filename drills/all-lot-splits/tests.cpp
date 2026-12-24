#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<int>;
using VV = std::vector<V>;

SAMPLE("the example") {
    CHECK_EQ(all_splits(V{200, 50, 100}, 200), (VV{{50, 50, 50, 50}, {50, 50, 100}, {100, 100}, {200}}));
}

SAMPLE("no way to do it") {
    CHECK_EQ(all_splits(V{4, 6}, 9), VV{});
    CHECK_EQ(all_splits(V{}, 9), VV{});
}

TEST("random sizes match counting each size in turn") {
    std::mt19937 rng(33);
    for (int round = 0; round < 500; ++round) {
        V sizes;
        for (int s = 1; s <= 9; ++s) if (rng() % 3 == 0) sizes.push_back(s);
        std::shuffle(sizes.begin(), sizes.end(), rng);
        const int qty = 1 + static_cast<int>(rng() % 14);
        VV partial{{}};
        for (int s : sizes) {
            VV next;
            for (const V& p : partial) {
                int sum = 0;
                for (int x : p) sum += x;
                V q = p;
                for (; sum <= qty; sum += s, q.push_back(s)) next.push_back(q);
            }
            partial = next;
        }
        VV want;
        for (V p : partial) {
            int sum = 0;
            for (int x : p) sum += x;
            std::sort(p.begin(), p.end());
            if (sum == qty) want.push_back(p);
        }
        std::sort(want.begin(), want.end());
        CHECK_EQ(all_splits(sizes, qty), want);
    }
}

TEST("sizes too large to use cost nothing") {
    V sizes;
    for (int i = 0; i < 100'000; ++i) sizes.push_back(1'000'000 - i);
    sizes.push_back(1), sizes.push_back(2);
    CHECK_EQ(all_splits(sizes, 1000).size(), 501);
}
