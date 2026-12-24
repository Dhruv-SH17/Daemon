#include "solution.hpp"
#include "harness.hpp"

static void check_single_cycle(const std::vector<std::uint32_t>& next, std::size_t n) {
    CHECK_EQ(next.size(), n);
    std::vector<bool> seen(n);
    std::size_t i = 0;
    for (std::size_t step = 0; step < n; ++step) {
        CHECK_MSG(i < n, "an index is out of range");
        CHECK_MSG(!seen[i], "the chain came back after " + std::to_string(step) + " steps, but there are " + std::to_string(n) + " slots");
        seen[i] = true;
        i = next[i];
    }
    CHECK_EQ(i, 0u);
}

SAMPLE("following a chain") {
    const std::vector<std::uint32_t> next{2, 0, 1};
    CHECK_EQ(follow(next, 0), 0u);
    CHECK_EQ(follow(next, 1), 2u);
    CHECK_EQ(follow(next, 2), 1u);
    CHECK_EQ(follow(next, 3), 0u);
}

SAMPLE("one cycle through 100 slots") {
    std::mt19937_64 rng(1);
    check_single_cycle(make_chain(100, rng), 100);
}

TEST("always a single cycle, whatever the size and seed") {
    std::mt19937_64 rng(2);
    for (std::size_t n = 1; n <= 60; ++n)
        for (int round = 0; round < 20; ++round) check_single_cycle(make_chain(n, rng), n);
    check_single_cycle(make_chain(50000, rng), 50000);
}

TEST("the order is random") {
    std::mt19937_64 a(3), b(4);
    const auto x = make_chain(10000, a), y = make_chain(10000, b);
    CHECK_MSG(x != y, "two seeds gave the same chain");
    std::size_t near = 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const std::size_t gap = x[i] > i ? x[i] - i : i - x[i];
        if (gap <= 16) ++near;
    }
    CHECK_MSG(near < 200, "too many steps go to a nearby slot, so the prefetcher could follow the chain");
}
