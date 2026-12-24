#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Bet = std::vector<Outcome>;

SAMPLE("a 60% coin at even money") {
    const Bet bet{{0.6, 1}, {0.4, -1}};
    CHECK_NEAR(kelly_fraction(bet), 0.2, 1e-6);
    CHECK_NEAR(growth(bet, 0.2), 0.020135513550688863, 1e-12);
}

SAMPLE("no edge, no bet") { CHECK_NEAR(kelly_fraction({{0.5, 1}, {0.5, -1}}), 0, 1e-6); }

TEST("a bad bet is not worth taking") {
    CHECK_NEAR(kelly_fraction({{0.4, 1}, {0.6, -1}}), 0, 1e-6);
    CHECK_NEAR(kelly_fraction({{1.0, -0.2}}), 0, 1e-6);
}

TEST("other odds: edge divided by odds") {
    CHECK_NEAR(kelly_fraction({{0.3, 3}, {0.7, -1}}), 0.2 / 3, 1e-6);
    CHECK_NEAR(kelly_fraction({{0.02, 99}, {0.98, -1}}), 1.0 / 99, 1e-6);
    CHECK_NEAR(kelly_fraction({{0.9, 0.5}, {0.1, -1}}), 0.7, 1e-6);
}

TEST("losing only part of the stake") {
    // 0.5 / (1 + f) = 0.25 / (1 - f / 2), so f = 0.5
    CHECK_NEAR(kelly_fraction({{0.5, 1}, {0.5, -0.5}}), 0.5, 1e-6);
}

TEST("never bet more than everything") {
    CHECK_NEAR(kelly_fraction({{0.9, 1}, {0.1, -0.5}}), 1, 1e-6);
    CHECK_NEAR(kelly_fraction({{0.5, 1}, {0.5, 0}}), 1, 1e-6);
    CHECK_NEAR(kelly_fraction({{1.0, 0.1}}), 1, 1e-6);
}

TEST("growth at the ends") {
    const Bet bet{{0.6, 1}, {0.4, -1}};
    CHECK_NEAR(growth(bet, 0), 0, 1e-12);
    CHECK_EQ(growth(bet, 1), -std::numeric_limits<double>::infinity());
    CHECK_NEAR(growth({{0.5, 1}, {0.5, -0.5}}, 1), 0, 1e-12);
}

TEST("random bets: nothing nearby grows faster") {
    std::mt19937 rng(3);
    std::uniform_real_distribution<double> u(0.05, 1);
    for (int g = 0; g < 300; ++g) {
        Bet bet{{u(rng), -1}};
        for (std::size_t n = 1 + rng() % 5; n > 0; --n) bet.push_back({u(rng), 4 * u(rng) - 1});
        double total = 0;
        for (const Outcome& o : bet) total += o.probability;
        for (Outcome& o : bet) o.probability /= total;
        const double f = kelly_fraction(bet);
        CHECK(f >= 0 && f <= 1);
        const double best = growth(bet, f);
        for (double step : {1e-3, 1e-2, 0.1, 0.3}) {
            if (f + step <= 1) CHECK(growth(bet, f + step) <= best + 1e-12);
            if (f - step >= 0) CHECK(growth(bet, f - step) <= best + 1e-12);
        }
    }
}
