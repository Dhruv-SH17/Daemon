#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>
using V = std::vector<int>;

SAMPLE("the example") { CHECK_EQ(longest_stretch(V{1, 2, 1, 3, 3, 1, 4}, 2), 4); }

SAMPLE("zero symbols, or no messages") {
    CHECK_EQ(longest_stretch(V{1, 2}, 0), 0);
    CHECK_EQ(longest_stretch(V{}, 3), 0);
}

TEST("k larger than the number of symbols") { CHECK_EQ(longest_stretch(V{1, -2, 1}, 10), 3); }

TEST("random streams match a full search") {
    std::mt19937 rng(6);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 14);
        for (auto& x : v) x = static_cast<int>(rng() % 5);
        const std::size_t k = rng() % 5;
        std::size_t want = 0;
        for (std::size_t i = 0; i < v.size(); ++i) {
            std::set<int> s;
            for (std::size_t j = i; j < v.size(); ++j) {
                s.insert(v[j]);
                if (s.size() <= k) want = std::max(want, j + 1 - i);
            }
        }
        CHECK_EQ(longest_stretch(v, k), want);
    }
}

TEST("200,000 messages with a long window") {
    V v(200'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<int>(i % 1000);
    CHECK_EQ(longest_stretch(v, 999), 999);
    CHECK_EQ(longest_stretch(v, 1000), 200'000);
}
