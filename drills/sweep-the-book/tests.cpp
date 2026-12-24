#include "solution.hpp"
#include "harness.hpp"
#include <random>

static void check(const Sweep& s, std::uint64_t filled, std::int64_t value, std::int64_t worst) {
    CHECK_EQ(s.filled, filled);
    CHECK_EQ(s.value, value);
    CHECK_EQ(s.worst, worst);
}
static const std::vector<Level> asks{{101, 100}, {102, 200}, {105, 500}};
static const std::vector<Level> bids{{99, 100}, {98, 200}, {95, 500}};

SAMPLE("a buy, with and without a limit") {
    check(sweep(Side::buy, asks, 250, {}), 250, 25400, 102);
    check(sweep(Side::buy, asks, 900, 102), 300, 30500, 102);
    CHECK_NEAR(slippage_bps(Side::buy, 100.0, {250, 25400, 102}), 160, 1e-9);
}

SAMPLE("a sell") {
    check(sweep(Side::sell, bids, 150, {}), 150, 99 * 100 + 98 * 50, 98);
    check(sweep(Side::sell, bids, 1000, 98), 300, 99 * 100 + 98 * 200, 98);
    CHECK_NEAR(slippage_bps(Side::sell, 100.0, {100, 9900, 99}), 100, 1e-9);
}

TEST("nothing to trade") {
    check(sweep(Side::buy, asks, 0, {}), 0, 0, 0);
    check(sweep(Side::buy, asks, 10, 100), 0, 0, 0);
    check(sweep(Side::sell, bids, 10, 100), 0, 0, 0);
    check(sweep(Side::buy, {}, 10, {}), 0, 0, 0);
}

TEST("the book runs out") {
    check(sweep(Side::buy, asks, 10'000, {}), 800, 101 * 100 + 102 * 200 + 105 * 500, 105);
    check(sweep(Side::buy, asks, 100, {}), 100, 10100, 101);  // exactly one level
}

TEST("large values, and a better price than mid") {
    const std::vector<Level> big{{1'000'000, 4'000'000'000u}, {1'000'001, 4'000'000'000u}};
    check(sweep(Side::buy, big, 5'000'000'000ull, {}), 5'000'000'000ull,
          1'000'000ll * 4'000'000'000ll + 1'000'001ll * 1'000'000'000ll, 1'000'001);
    CHECK_NEAR(slippage_bps(Side::buy, 200.0, {4, 798, 199}), -25, 1e-9);
}

TEST("matches a unit-by-unit model") {
    std::mt19937 rng(4);
    for (int round = 0; round < 3000; ++round) {
        const Side side = rng() % 2 ? Side::buy : Side::sell;
        std::vector<Level> levels;
        std::int64_t px = 50;
        for (std::size_t i = rng() % 5; i > 0; --i) {
            px += (side == Side::buy ? 1 : -1) * static_cast<std::int64_t>(1 + rng() % 3);
            levels.push_back({px, static_cast<std::uint32_t>(1 + rng() % 6)});
        }
        const std::uint64_t qty = rng() % 20;
        const std::int64_t limit = 40 + static_cast<std::int64_t>(rng() % 21);
        std::uint64_t n = 0;
        std::int64_t value = 0, worst = 0;
        for (const Level& l : levels)
            for (std::uint32_t k = 0; k < l.qty && n < qty; ++k)
                if (side == Side::buy ? l.price <= limit : l.price >= limit) { ++n; value += l.price; worst = l.price; }
        check(sweep(side, levels, qty, limit), n, value, worst);
    }
}
