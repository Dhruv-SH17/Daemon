#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("the example") {
    Position p;
    p.on_fill(Side::buy, 100, 10.0);
    p.on_fill(Side::buy, 100, 12.0);
    CHECK_EQ(p.quantity(), 200);
    CHECK_NEAR(p.average_price(), 11, 1e-6);
    p.on_fill(Side::sell, 50, 13.0);
    CHECK_NEAR(p.realised(), 100, 1e-6);
    CHECK_NEAR(p.average_price(), 11, 1e-6);
    CHECK_NEAR(p.unrealised(12.0), 150, 1e-6);
    p.on_fill(Side::sell, 250, 10.0);
    CHECK_EQ(p.quantity(), -100);
    CHECK_NEAR(p.average_price(), 10, 1e-6);
    CHECK_NEAR(p.realised(), -50, 1e-6);
}

SAMPLE("a short position") {
    Position p;
    p.on_fill(Side::sell, 10, 50.0);
    CHECK_EQ(p.quantity(), -10);
    CHECK_NEAR(p.unrealised(45.0), 50, 1e-6);
    p.on_fill(Side::buy, 4, 45.0);
    CHECK_NEAR(p.realised(), 20, 1e-6);
    CHECK_NEAR(p.average_price(), 50, 1e-6);
    p.on_fill(Side::sell, 6, 48.0);
    CHECK_NEAR(p.average_price(), 49, 1e-6);
}

TEST("flat again") {
    Position p;
    CHECK_NEAR(p.unrealised(100), 0, 0);
    p.on_fill(Side::buy, 5, 20.0);
    p.on_fill(Side::sell, 5, 21.0);
    CHECK_EQ(p.quantity(), 0);
    CHECK_NEAR(p.average_price(), 0, 0);
    CHECK_NEAR(p.unrealised(1000), 0, 0);
    CHECK_NEAR(p.realised(), 5, 1e-6);
    p.on_fill(Side::sell, 5, 30.0);
    CHECK_NEAR(p.average_price(), 30, 1e-6);
    CHECK_NEAR(p.realised(), 5, 1e-6);
}

TEST("flipping from short to long") {
    Position p;
    p.on_fill(Side::sell, 10, 100.0);
    p.on_fill(Side::buy, 25, 90.0);
    CHECK_EQ(p.quantity(), 15);
    CHECK_NEAR(p.realised(), 100, 1e-6);
    CHECK_NEAR(p.average_price(), 90, 1e-6);
    CHECK_NEAR(p.unrealised(92), 30, 1e-6);
}

TEST("total P&L equals cash plus position times mark") {
    std::mt19937 rng(6);
    for (int round = 0; round < 200; ++round) {
        Position p;
        double cash = 0;
        std::int64_t qty = 0;
        for (int i = 0; i < 100; ++i) {
            const bool buy = rng() % 2;
            const auto n = static_cast<std::int64_t>(1 + rng() % 20);
            const double price = 90 + 0.25 * static_cast<double>(rng() % 80);
            p.on_fill(buy ? Side::buy : Side::sell, n, price);
            qty += buy ? n : -n;
            cash -= (buy ? 1 : -1) * static_cast<double>(n) * price;
            CHECK_EQ(p.quantity(), qty);
            const double mark = 90 + 0.25 * static_cast<double>(rng() % 80);
            CHECK_NEAR(p.realised() + p.unrealised(mark), cash + static_cast<double>(qty) * mark, 1e-6);
        }
    }
}
