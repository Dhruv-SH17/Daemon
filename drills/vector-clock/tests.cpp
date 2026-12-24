#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("two nodes and one message") {
    VectorClock a(2, 0), b(2, 1);
    const Stamp sent = a.tick();
    CHECK_EQ(sent, (Stamp{1, 0}));
    const Stamp own = b.tick();
    CHECK_EQ(own, (Stamp{0, 1}));
    const Stamp got = b.receive(sent);
    CHECK_EQ(got, (Stamp{1, 2}));
    CHECK(compare(sent, got) == Order::Before);
    CHECK(compare(got, sent) == Order::After);
    CHECK(compare(sent, own) == Order::Concurrent);
}

TEST("compare") {
    CHECK(compare({1, 2, 3}, {1, 2, 3}) == Order::Equal);
    CHECK(compare({1, 2, 3}, {1, 2, 4}) == Order::Before);
    CHECK(compare({2, 2, 3}, {1, 2, 3}) == Order::After);
    CHECK(compare({0, 5, 0}, {1, 0, 0}) == Order::Concurrent);
    CHECK(compare({1, 0, 0}, {0, 5, 0}) == Order::Concurrent);
}

TEST("an old message doesn't erase newer knowledge") {
    VectorClock a(3, 0), b(3, 1), c(3, 2);
    const Stamp a1 = a.tick();
    const Stamp b1 = b.receive(a.tick());
    c.receive(b1);
    CHECK_EQ(c.receive(a1), (Stamp{2, 1, 2}));
}

TEST("matches cause and effect in random histories") {
    std::mt19937 rng(5);
    for (int round = 0; round < 30; ++round) {
        constexpr std::size_t kNodes = 4;
        std::vector<VectorClock> clocks;
        for (std::size_t i = 0; i < kNodes; ++i) clocks.emplace_back(kNodes, i);
        std::vector<Stamp> stamps;
        std::vector<std::vector<bool>> causes;  // causes[e][f]: f happened before e
        std::vector<int> last(kNodes, -1);
        for (int e = 0; e < 40; ++e) {
            const std::size_t node = rng() % kNodes;
            std::vector<bool> before(40);
            auto include = [&](int f) {
                before[static_cast<std::size_t>(f)] = true;
                for (std::size_t g = 0; g < 40; ++g) if (causes[static_cast<std::size_t>(f)][g]) before[g] = true;
            };
            if (last[node] >= 0) include(last[node]);
            if (e > 0 && rng() % 2) {
                const int f = static_cast<int>(rng() % static_cast<unsigned>(e));
                include(f);
                stamps.push_back(clocks[node].receive(stamps[static_cast<std::size_t>(f)]));
            } else {
                stamps.push_back(clocks[node].tick());
            }
            causes.push_back(before);
            last[node] = e;
        }
        for (std::size_t e = 0; e < 40; ++e) {
            for (std::size_t f = 0; f < e; ++f) {
                const Order want = causes[e][f] ? Order::Before : Order::Concurrent;
                CHECK_MSG(compare(stamps[f], stamps[e]) == want, "compare(" + jh::show(stamps[f]) + ", " + jh::show(stamps[e]) + ") should be " + (causes[e][f] ? "Before" : "Concurrent"));
            }
        }
    }
}
