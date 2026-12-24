#include "solution.hpp"
#include "harness.hpp"
#include <atomic>
#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {
Fill buy(std::uint64_t id, std::string symbol, std::int64_t quantity, std::int64_t price, std::int64_t time = 0) { return {id, std::move(symbol), Side::Buy, quantity, price, time}; }
Fill sell(std::uint64_t id, std::string symbol, std::int64_t quantity, std::int64_t price, std::int64_t time = 0) { return {id, std::move(symbol), Side::Sell, quantity, price, time}; }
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
                const Fill f{id, symbols[rng() % 4], rng() % 2 ? Side::Buy : Side::Sell, quantity, price, static_cast<std::int64_t>(rng() % 60)};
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
            const std::int64_t time = static_cast<std::int64_t>(rng() % 64) - 2;
            std::int64_t then = 0;
            for (const auto& [_, m] : model) {
                if (!m.busted && m.fill.symbol == s && m.fill.time <= time) then += m.fill.side == Side::Buy ? m.fill.quantity : -m.fill.quantity;
            }
            CHECK_EQ(p.position_at(s, time), then);
        }
    }
}

SAMPLE("the position at a time in the past") {
    Positions p;
    p.apply(buy(1, "VOD", 100, 50, 1000));
    p.apply(sell(2, "VOD", 40, 53, 2000));
    CHECK_EQ(p.position_at("VOD", 999), 0);
    CHECK_EQ(p.position_at("VOD", 1000), 100);
    CHECK_EQ(p.position_at("VOD", 1999), 100);
    CHECK_EQ(p.position_at("VOD", 2000), 60);
    CHECK_EQ(p.position_at("VOD", 9999), 60);
    CHECK_EQ(p.position_at("BP", 2000), 0);
}

SAMPLE("a late fill changes the past from when it traded") {
    Positions p;
    p.apply(buy(1, "VOD", 100, 50, 1000));
    p.apply(buy(2, "VOD", 10, 50, 3000));
    p.apply(sell(3, "VOD", 30, 50, 2000));
    CHECK_EQ(p.position_at("VOD", 1500), 100);
    CHECK_EQ(p.position_at("VOD", 2500), 70);
    CHECK_EQ(p.position_at("VOD", 3000), 80);
}

TEST("fills at the same time all count") {
    Positions p;
    p.apply(buy(1, "VOD", 1, 50, 1000));
    p.apply(buy(2, "VOD", 2, 50, 1000));
    p.apply(buy(3, "VOD", 4, 50, 500));
    p.apply(buy(4, "VOD", 8, 50, 1000));
    CHECK_EQ(p.position_at("VOD", 999), 4);
    CHECK_EQ(p.position_at("VOD", 1000), 15);
}

TEST("busts and corrections change the past too") {
    Positions p;
    p.apply(buy(1, "VOD", 100, 50, 1000));
    p.apply(buy(2, "VOD", 10, 50, 2000));
    CHECK(p.correct(1, 60, 50));
    CHECK_EQ(p.position_at("VOD", 1000), 60);
    CHECK_EQ(p.position_at("VOD", 2000), 70);
    CHECK(p.bust(1));
    CHECK_EQ(p.position_at("VOD", 1500), 0);
    CHECK_EQ(p.position_at("VOD", 2000), 10);
}

// Compares with a scan of one symbol's fills.
PERF_TEST("asking about the past doesn't read every fill") {
    constexpr std::int64_t n = 200'000;
    Positions p;
    std::vector<std::pair<std::int64_t, std::int64_t>> scan;
    for (std::int64_t i = 0; i < n; ++i) {
        // Every hundredth fill is a little late.
        const std::int64_t time = i * 10 - (i % 100 == 0 && i ? 45 : 0);
        p.apply(buy(static_cast<std::uint64_t>(i), "VOD", 1, 50, time));
        scan.emplace_back(time, 1);
    }
    std::int64_t time = n * 5;
    const double scan_ns = jh::best_ns(10, [&] {
        ++time;
        std::int64_t total = 0;
        for (const auto& [t, q] : scan) total += t <= time ? q : 0;
        jh::do_not_optimize(total);
    });
    constexpr int queries = 1000;
    const double query_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < queries; ++i) jh::do_not_optimize(p.position_at("VOD", (i * 7919) % (n * 10)));
    }) / queries;
    jh::metric("a scan of 200,000 fills", scan_ns, "ns");
    jh::metric("position_at", query_ns, "ns");
    CHECK_EQ(p.position_at("VOD", n * 10), n);
    CHECK_MSG(query_ns * 10 < scan_ns, "position_at should be at least 10 times faster than a scan of the symbol's fills");
}

SAMPLE("both legs of a spread, and a snapshot") {
    Positions p;
    const std::vector<Fill> legs{buy(1, "VOD", 10, 50), sell(2, "BP", 5, 70)};
    CHECK_EQ(p.apply_all(legs), 2);
    CHECK_EQ(p.apply_all(legs), 0);
    const auto all = p.snapshot();
    CHECK_EQ(all.size(), 2);
    CHECK_EQ(all[0].symbol, "BP");
    CHECK_EQ(all[0].position, -5);
    CHECK_EQ(all[0].cash, 350);
    CHECK_EQ(all[1].symbol, "VOD");
    CHECK_EQ(all[1].position, 10);
    CHECK_EQ(all[1].cash, -500);
}

TEST("repeats inside a batch are skipped, and the rest applied") {
    Positions p;
    p.apply(buy(1, "VOD", 10, 50));
    const std::vector<Fill> batch{buy(1, "VOD", 10, 50), buy(2, "VOD", 1, 50), buy(2, "VOD", 1, 50), buy(3, "VOD", 2, 50)};
    CHECK_EQ(p.apply_all(batch), 2);
    CHECK_EQ(p.position("VOD"), 13);
    CHECK_EQ(p.apply_all({}), 0);
}

TEST("a snapshot is empty at first, and keeps symbols that have closed") {
    Positions p;
    CHECK_EQ(p.snapshot().size(), 0);
    p.apply(buy(1, "VOD", 10, 50));
    p.apply(sell(2, "VOD", 10, 52));
    p.apply(buy(3, "BP", 10, 50));
    p.bust(3);
    const auto all = p.snapshot();
    CHECK_EQ(all.size(), 2);
    CHECK_EQ(all[0].position, 0);
    CHECK_EQ(all[0].cash, 0);
    CHECK_EQ(all[1].position, 0);
    CHECK_EQ(all[1].cash, 20);
}

THREAD_TEST("no snapshot ever shows half a spread") {
    Positions p;
    std::atomic<int> writing{2};
    std::vector<std::thread> threads;
    for (std::uint64_t t = 0; t < 2; ++t) {
        threads.emplace_back([&, t] {
            const std::string other(1, static_cast<char>('B' + t));
            for (std::uint64_t i = 0; i < 800; ++i) {
                const std::uint64_t id = t * 1'000'000 + 2 * i;
                const std::vector<Fill> legs{buy(id, "A", 3, 10, static_cast<std::int64_t>(i)), sell(id + 1, other, 3, 10, static_cast<std::int64_t>(i))};
                CHECK_EQ(p.apply_all(legs), 2);
            }
            writing.fetch_sub(1);
        });
    }
    for (int t = 0; t < 2; ++t) {
        threads.emplace_back([&] {
            while (writing.load() > 0) {
                std::int64_t position = 0, cash = 0;
                for (const Position& s : p.snapshot()) position += s.position, cash += s.cash;
                CHECK_MSG(position == 0 && cash == 0, "a snapshot had one leg of a spread without the other");
                CHECK(p.position("A") >= 0);
                CHECK(p.position_at("A", 100) <= 606);
                CHECK_EQ(p.pnl("A", 10), 0);
            }
        });
    }
    for (auto& t : threads) t.join();
    CHECK_EQ(p.position("A"), 4800);
    CHECK_EQ(p.position("B"), -2400);
}

THREAD_TEST("the same fills on two connections count once") {
    Positions p;
    std::atomic<int> added{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 2; ++t) {
        threads.emplace_back([&] {
            for (std::uint64_t i = 0; i < 2000; ++i) added.fetch_add(p.apply(buy(i, "A", 1, 10, static_cast<std::int64_t>(i))));
        });
    }
    std::atomic<int> busted{0};
    for (int t = 0; t < 2; ++t) {
        threads.emplace_back([&] {
            for (std::uint64_t i = 0; i < 2000; i += 2) busted.fetch_add(p.bust(i));
        });
    }
    for (auto& t : threads) t.join();
    CHECK_EQ(added.load(), 2000);
    CHECK(busted.load() <= 1000);
    CHECK_EQ(p.position("A"), 2000 - busted.load());
}
