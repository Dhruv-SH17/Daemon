#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>
using V = std::vector<int>;

SAMPLE("the examples") {
    CHECK_EQ(fewest_orders(V{1, 3, 4}, 6), 2);
    CHECK_EQ(fewest_orders(V{4, 6}, 9), -1);
}

TEST("edges") {
    CHECK_EQ(fewest_orders(V{}, 0), 0);
    CHECK_EQ(fewest_orders(V{}, 5), -1);
    CHECK_EQ(fewest_orders(V{5}, 0), 0);
    CHECK_EQ(fewest_orders(V{5}, 5), 1);
    CHECK_EQ(fewest_orders(V{2'000'000'000, 1}, 3), 3);
}

TEST("random sizes match a level-by-level search") {
    std::mt19937 rng(30);
    for (int round = 0; round < 1500; ++round) {
        V sizes(rng() % 4);
        for (auto& s : sizes) s = 1 + static_cast<int>(rng() % 12);
        const int qty = static_cast<int>(rng() % 40);
        std::set<int> reached{0};
        int want = -1;
        for (int n = 0; n <= qty && want < 0; ++n) {
            if (reached.contains(qty)) want = n;
            std::set<int> next;
            for (int r : reached) for (int s : sizes) if (r + s <= qty) next.insert(r + s);
            reached = next;
        }
        CHECK_EQ(fewest_orders(sizes, qty), want);
    }
}

TEST("50 sizes and a quantity of 100,000") {
    V sizes;
    for (int i = 0; i < 50; ++i) sizes.push_back(51 + i);
    CHECK_EQ(fewest_orders(sizes, 100'000), 1000);
    for (int& s : sizes) s *= 2;
    CHECK_EQ(fewest_orders(sizes, 99'999), -1);
}
