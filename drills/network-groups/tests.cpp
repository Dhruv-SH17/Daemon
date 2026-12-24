#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("the example") {
    Network net(4);
    CHECK(net.link(0, 1));
    CHECK(net.link(1, 2));
    CHECK(!net.link(0, 2));
    CHECK(net.connected(0, 2));
    CHECK(!net.connected(0, 3));
    CHECK_EQ(net.group_size(1), 3);
    CHECK_EQ(net.groups(), 2);
}

SAMPLE("a machine and itself") {
    Network net(1);
    CHECK(net.connected(0, 0));
    CHECK(!net.link(0, 0));
    CHECK_EQ(net.group_size(0), 1);
    CHECK_EQ(net.groups(), 1);
}

TEST("random links match relabelling every machine") {
    std::mt19937 rng(26);
    for (int round = 0; round < 300; ++round) {
        const std::size_t n = 1 + rng() % 12;
        Network net(n);
        std::vector<std::size_t> label(n);
        for (std::size_t i = 0; i < n; ++i) label[i] = i;
        for (int i = 0; i < 20; ++i) {
            const std::size_t a = rng() % n, b = rng() % n, from = label[a], to = label[b];
            CHECK_EQ(net.link(a, b), from != to);
            for (auto& l : label) if (l == from) l = to;
            const std::size_t x = rng() % n, y = rng() % n;
            CHECK_EQ(net.connected(x, y), label[x] == label[y]);
            CHECK_EQ(net.group_size(x), std::count(label.begin(), label.end(), label[x]));
            auto distinct = label;
            std::sort(distinct.begin(), distinct.end());
            CHECK_EQ(net.groups(), std::unique(distinct.begin(), distinct.end()) - distinct.begin());
        }
    }
}

TEST("200,000 machines linked in a chain, in both directions") {
    constexpr std::size_t n = 200'000;
    Network up(n), down(n);
    for (std::size_t i = 1; i < n; ++i) {
        CHECK(up.link(0, i));
        CHECK(down.link(i, 0));
        CHECK(up.connected(0, i));
        CHECK(down.connected(i, 0));
    }
    CHECK_EQ(up.group_size(0), n);
    CHECK_EQ(down.groups(), 1);
}
