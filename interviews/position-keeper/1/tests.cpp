#include "solution.hpp"
#include "harness.hpp"
#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {
Fill buy(std::uint64_t id, std::string symbol, std::int64_t quantity, std::int64_t price) { return {id, std::move(symbol), Side::Buy, quantity, price}; }
Fill sell(std::uint64_t id, std::string symbol, std::int64_t quantity, std::int64_t price) { return {id, std::move(symbol), Side::Sell, quantity, price}; }
}

SAMPLE("the example") {
    Positions p;
    p.apply(buy(1, "VOD", 100, 50));
    p.apply(sell(2, "VOD", 40, 53));
    CHECK_EQ(p.position("VOD"), 60);
    CHECK_EQ(p.pnl("VOD", 52), 240);
}

SAMPLE("a symbol that never traded") {
    const Positions p;
    CHECK_EQ(p.position("BP"), 0);
    CHECK_EQ(p.pnl("BP", 100), 0);
}

TEST("a short position makes money when the price falls") {
    Positions p;
    p.apply(sell(1, "BP", 10, 500));
    CHECK_EQ(p.position("BP"), -10);
    CHECK_EQ(p.pnl("BP", 480), 200);
    CHECK_EQ(p.pnl("BP", 510), -100);
}

TEST("a closed position keeps its profit, whatever the mark") {
    Positions p;
    p.apply(buy(1, "BP", 10, 500));
    p.apply(sell(2, "BP", 10, 507));
    CHECK_EQ(p.position("BP"), 0);
    CHECK_EQ(p.pnl("BP", 1), 70);
    CHECK_EQ(p.pnl("BP", 100000), 70);
}

TEST("symbols are separate, and prices can be negative") {
    Positions p;
    p.apply(buy(1, "CL", 5, -37));
    p.apply(buy(2, "CLX", 7, 10));
    CHECK_EQ(p.position("CL"), 5);
    CHECK_EQ(p.position("CLX"), 7);
    CHECK_EQ(p.pnl("CL", -30), 35);
    CHECK_EQ(p.pnl("CLX", 10), 0);
}
