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

SAMPLE("a repeated fill counts once") {
    Positions p;
    CHECK(p.apply(buy(1, "VOD", 100, 50)));
    CHECK(!p.apply(buy(1, "VOD", 100, 50)));
    CHECK(!p.apply(sell(1, "BP", 7, 9)));
    CHECK_EQ(p.position("VOD"), 100);
    CHECK_EQ(p.position("BP"), 0);
}

SAMPLE("busts and corrections") {
    Positions p;
    p.apply(buy(1, "VOD", 100, 50));
    p.apply(sell(2, "VOD", 40, 53));
    CHECK(p.correct(2, 30, 54));
    CHECK_EQ(p.position("VOD"), 70);
    CHECK_EQ(p.pnl("VOD", 50), 120);
    CHECK(p.bust(1));
    CHECK_EQ(p.position("VOD"), -30);
    CHECK_EQ(p.pnl("VOD", 50), 120);
    CHECK(!p.bust(3));
    CHECK(!p.correct(3, 1, 1));
}

TEST("a busted fill stays busted") {
    Positions p;
    p.apply(buy(1, "VOD", 100, 50));
    CHECK(p.bust(1));
    CHECK(!p.bust(1));
    CHECK(!p.correct(1, 5, 5));
    CHECK_MSG(!p.apply(buy(1, "VOD", 100, 50)), "a busted fill that's sent again is still a repeat");
    CHECK_EQ(p.position("VOD"), 0);
    CHECK_EQ(p.pnl("VOD", 99), 0);
}

TEST("a fill can be corrected again, and then busted") {
    Positions p;
    p.apply(sell(1, "VOD", 10, 50));
    CHECK(p.correct(1, 20, 60));
    CHECK(p.correct(1, 5, 40));
    CHECK_EQ(p.position("VOD"), -5);
    CHECK_EQ(p.pnl("VOD", 0), 200);
    CHECK(p.bust(1));
    CHECK_EQ(p.position("VOD"), 0);
    CHECK_EQ(p.pnl("VOD", 7), 0);
}

TEST("random operations match a simple model") {
    std::mt19937 rng(5);
    const std::vector<std::string> symbols{"A", "B", "C", "D"};
    Positions p;
    struct State { Fill fill; bool busted; };
    std::map<std::uint64_t, State> model;
    for (int step = 0; step < 5000; ++step) {
        const std::uint64_t id = rng() % 400;
        const std::int64_t quantity = 1 + rng() % 50, price = static_cast<std::int64_t>(rng() % 200) - 50;
        const auto it = model.find(id);
        const bool known = it != model.end() && !it->second.busted;
        switch (rng() % 4) {
            case 0:
                CHECK_EQ(p.bust(id), known);
                if (known) it->second.busted = true;
                break;
            case 1:
                CHECK_EQ(p.correct(id, quantity, price), known);
                if (known) it->second.fill.quantity = quantity, it->second.fill.price = price;
                break;
            default: {
                const Fill f{id, symbols[rng() % 4], rng() % 2 ? Side::Buy : Side::Sell, quantity, price};
                CHECK_EQ(p.apply(f), it == model.end());
                model.try_emplace(id, State{f, false});
            }
        }
        if (step % 10) continue;
        for (const auto& s : symbols) {
            std::int64_t position = 0, pnl = 0;
            for (const auto& [_, m] : model) {
                if (m.busted || m.fill.symbol != s) continue;
                const std::int64_t q = m.fill.side == Side::Buy ? m.fill.quantity : -m.fill.quantity;
                position += q;
                pnl += q * (77 - m.fill.price);
            }
            CHECK_EQ(p.position(s), position);
            CHECK_EQ(p.pnl(s, 77), pnl);
        }
    }
}
