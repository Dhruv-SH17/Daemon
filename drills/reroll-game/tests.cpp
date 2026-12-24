#include "solution.hpp"
#include "harness.hpp"
#include <random>

static const std::vector<double> kDie{1, 2, 3, 4, 5, 6};

SAMPLE("a normal die with no fee") {
    CHECK_NEAR(game_value(kDie, 1, 0), 3.5, 1e-9);
    CHECK_NEAR(game_value(kDie, 2, 0), 4.25, 1e-9);
    CHECK_NEAR(game_value(kDie, 3, 0), 14.0 / 3, 1e-9);
}

SAMPLE("when to roll again") {
    CHECK(should_reroll(kDie, 4, 2, 0));
    CHECK(!should_reroll(kDie, 4, 1, 0));
}

TEST("each further roll costs a fee") {
    CHECK_NEAR(game_value(kDie, 1, 0.5), 3.5, 1e-9);
    CHECK_NEAR(game_value(kDie, 2, 0.5), 4.0, 1e-9);
    CHECK_NEAR(game_value(kDie, 3, 0.5), 4.25, 1e-9);
    CHECK_NEAR(game_value(kDie, 5, 100), 3.5, 1e-9);
    CHECK(!should_reroll(kDie, 3.2, 1, 0.5));
    CHECK(should_reroll(kDie, 2.9, 1, 0.5));
}

TEST("nothing left to roll") {
    CHECK(!should_reroll(kDie, 1, 0, 0));
    CHECK(!should_reroll(kDie, -100, 0, 0));
}

TEST("negative and repeated payoffs") {
    CHECK_NEAR(game_value({-3}, 4, 1), -3, 1e-9);
    CHECK_NEAR(game_value({-10, -4}, 1, 0), -7, 1e-9);
    CHECK_NEAR(game_value({-10, -4}, 2, 0), -5.5, 1e-9);
    CHECK_NEAR(game_value({30, 0, -10, 0}, 3, 2), 13.3125, 1e-9);
    CHECK(should_reroll({-10, -4}, -10, 1, 0));
}

TEST("many rolls approach the best face") {
    CHECK_NEAR(game_value(kDie, 1000, 0), 6, 1e-9);
    CHECK(game_value(kDie, 100'000, 0.5) < 6);
}

// The slow way: try every rule of the form "keep anything of at least t[i] on roll i".
static double best_rule(const std::vector<double>& pay, int rolls, double fee) {
    if (rolls == 1) {
        double s = 0;
        for (double x : pay) s += x;
        return s / static_cast<double>(pay.size());
    }
    const double rest = best_rule(pay, rolls - 1, fee) - fee;
    double best = rest;  // never keep the first roll
    for (double t : pay) {
        double s = 0;
        for (double x : pay) s += x >= t ? x : rest;
        best = std::max(best, s / static_cast<double>(pay.size()));
    }
    return best;
}

TEST("random games match the best of all threshold rules") {
    std::mt19937 rng(7);
    for (int g = 0; g < 300; ++g) {
        std::vector<double> pay(1 + rng() % 8);
        for (double& x : pay) x = static_cast<double>(rng() % 41) - 20;
        const int rolls = 1 + static_cast<int>(rng() % 6);
        const double fee = static_cast<double>(rng() % 9) / 4;
        CHECK_NEAR(game_value(pay, rolls, fee), best_rule(pay, rolls, fee), 1e-9);
    }
}
