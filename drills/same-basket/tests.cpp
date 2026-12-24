#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>
using B = std::vector<std::vector<std::string>>;
using G = std::vector<int>;

SAMPLE("the example") {
    CHECK_EQ(group_baskets(B{{"IBM", "MSFT"}, {"AAPL"}, {"MSFT", "IBM"}}), (G{0, 1, 0}));
}

SAMPLE("repeats count") {
    CHECK_EQ(group_baskets(B{{"A", "A", "B"}, {"A", "B"}, {"A", "B", "A"}}), (G{0, 1, 0}));
}

TEST("symbols that join into the same text are still different") {
    CHECK_EQ(group_baskets(B{{"AB", "C"}, {"A", "BC"}, {"ABC"}}), (G{0, 1, 2}));
}

TEST("empty baskets") {
    CHECK_EQ(group_baskets(B{}), G{});
    CHECK_EQ(group_baskets(B{{}, {"A"}, {}}), (G{0, 1, 0}));
}

TEST("random baskets match a slow reference") {
    std::mt19937 rng(3);
    for (int round = 0; round < 500; ++round) {
        B b(rng() % 12);
        for (auto& x : b) {
            x.resize(rng() % 4);
            for (auto& s : x) s = std::string(1 + rng() % 2, static_cast<char>('A' + rng() % 2));
        }
        std::map<std::map<std::string, int>, int> groups;
        G want;
        for (const auto& x : b) {
            std::map<std::string, int> counts;
            for (const auto& s : x) ++counts[s];
            want.push_back(groups.try_emplace(counts, static_cast<int>(groups.size())).first->second);
        }
        CHECK_EQ(group_baskets(b), want);
    }
}

TEST("50,000 different baskets") {
    B b(50'000);
    G want;
    for (int i = 0; i < 50'000; ++i) {
        std::string s;
        for (int n = i; s.size() < 4; n /= 26) s += static_cast<char>('A' + n % 26);
        b[static_cast<std::size_t>(i)] = {"ZZ", s};
        want.push_back(i);
    }
    CHECK_EQ(group_baskets(b), want);
}
