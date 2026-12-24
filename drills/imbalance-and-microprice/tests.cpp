#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Levels = std::vector<Level>;

SAMPLE("the example") {
    const Levels bids{{100, 900}, {99, 100}}, asks{{101, 100}, {102, 500}};
    CHECK_NEAR(imbalance(bids, asks, 1), 0.8, 1e-12);
    CHECK_NEAR(imbalance(bids, asks, 2), 0.25, 1e-12);
    CHECK(microprice(bids[0], asks[0]).has_value());
    CHECK_NEAR(*microprice(bids[0], asks[0]), 100.9, 1e-10);
}

SAMPLE("more sellers than buyers") {
    const Levels bids{{100, 1}}, asks{{102, 3}};
    CHECK_NEAR(imbalance(bids, asks, 5), -0.5, 1e-12);
    CHECK_NEAR(*microprice(bids[0], asks[0]), 100.5, 1e-10);
}

TEST("empty sides") {
    const Levels some{{100, 7}};
    CHECK_NEAR(imbalance({}, {}, 3), 0, 0);
    CHECK_NEAR(imbalance(some, some, 0), 0, 0);
    CHECK_NEAR(imbalance(some, {}, 3), 1, 1e-12);
    CHECK_NEAR(imbalance({}, some, 3), -1, 1e-12);
    CHECK(!microprice({100, 0}, {101, 0}));
    CHECK_NEAR(*microprice({100, 5}, {101, 0}), 101, 1e-10);
}

TEST("very large quantities and prices") {
    const std::uint32_t big = 4'294'967'295u;
    const Levels bids{{10, big}, {9, big}, {8, big}}, asks{{11, big}};
    CHECK_NEAR(imbalance(bids, asks, 3), 0.5, 1e-12);
    CHECK_NEAR(*microprice({1'000'000'000'000, big}, {1'000'000'000'002, big}), 1'000'000'000'001.0, 1);
}

TEST("the microprice is the mid plus half the spread times the imbalance") {
    std::mt19937 rng(1);
    for (int i = 0; i < 2000; ++i) {
        const Level b{static_cast<std::int64_t>(1000 + rng() % 50), static_cast<std::uint32_t>(1 + rng() % 500)};
        const Level a{b.price + 1 + static_cast<std::int64_t>(rng() % 5), static_cast<std::uint32_t>(1 + rng() % 500)};
        const double mid = static_cast<double>(a.price + b.price) / 2, half = static_cast<double>(a.price - b.price) / 2;
        CHECK_NEAR(*microprice(b, a), mid + half * imbalance(Levels{b}, Levels{a}, 1), 1e-8);
    }
}
