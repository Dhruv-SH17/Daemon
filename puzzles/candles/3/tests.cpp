#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <optional>
#include <random>
#include <vector>

namespace {
using Ids = std::vector<std::uint64_t>;
constexpr std::int64_t trillion = 1'000'000'000'000;
}

SAMPLE("without a draught, nothing changes") {
    Candles table;
    CHECK(table.light(1, trillion));
    CHECK(table.light(2, 5));
    CHECK(table.light(3, 2));
    CHECK_EQ(table.advance(10), (Ids{3, 2}));
    CHECK_EQ(table.advance(trillion - 11), Ids{});
    CHECK_EQ(table.burning(), 1);
    CHECK_EQ(table.advance(1), Ids{1});
    CHECK_EQ(table.burning(), 0);
}

SAMPLE("earliest first, then the order they were lit") {
    Candles table;
    table.light(30, 4);
    table.light(10, 7);
    table.light(20, 4);
    CHECK_EQ(table.advance(1), Ids{});
    table.light(5, 3);  // goes out with 30 and 20
    table.light(40, 1);
    CHECK_EQ(table.advance(100), (Ids{40, 30, 20, 5, 10}));
}

TEST("a candle goes out exactly at the end of its time") {
    Candles table;
    table.light(1, 5);
    CHECK_EQ(table.advance(4), Ids{});
    CHECK_EQ(table.advance(0), Ids{});
    CHECK_EQ(table.burning(), 1);
    CHECK_EQ(table.advance(1), Ids{1});
    CHECK_EQ(table.advance(0), Ids{});
}

TEST("time counts from when the candle was lit") {
    Candles table;
    CHECK_EQ(table.advance(trillion), Ids{});
    table.light(1, 10);
    CHECK_EQ(table.advance(9), Ids{});
    CHECK_EQ(table.advance(1), Ids{1});
}

TEST("an id is taken while its candle burns, and free afterwards") {
    Candles table;
    CHECK(table.light(7, 3));
    CHECK(!table.light(7, 1));
    CHECK_EQ(table.advance(2), Ids{});
    CHECK_EQ(table.burning(), 1);
    CHECK_EQ(table.advance(1), Ids{7});
    CHECK(table.light(7, 2));
    CHECK_EQ(table.advance(1), Ids{});
    CHECK_EQ(table.advance(1), Ids{7});
}

TEST("many long visits") {
    Candles table;
    for (std::uint64_t i = 0; i < 1000; ++i) table.light(i, trillion);
    table.light(5000, trillion - 1);
    for (int i = 0; i < 1000; ++i) CHECK_EQ(table.advance(trillion / 2000), Ids{});
    CHECK_EQ(table.advance(trillion / 2).size(), 1001);
    for (std::uint64_t i = 0; i < 1000; ++i) {
        table.light(i, trillion);
        CHECK_EQ(table.advance(trillion), Ids{i});
    }
}

TEST("random visits match looking every second") {
    std::mt19937 rng(7);
    Candles table;
    struct Candle { std::uint64_t id; std::int64_t left; };
    std::vector<Candle> model;  // in the order they were lit
    for (int step = 0; step < 6000; ++step) {
        if (rng() % 3) {
            const std::uint64_t id = rng() % 80;
            const std::int64_t seconds = 1 + rng() % 30;
            const bool fresh = std::none_of(model.begin(), model.end(), [&](const Candle& c) { return c.id == id; });
            CHECK_EQ(table.light(id, seconds), fresh);
            if (fresh) model.push_back({id, seconds});
        } else {
            const std::int64_t seconds = rng() % 12;
            Ids expected;
            for (std::int64_t s = 0; s < seconds; ++s) {
                for (Candle& c : model) --c.left;
                std::erase_if(model, [&](const Candle& c) {
                    if (c.left > 0) return false;
                    expected.push_back(c.id);
                    return true;
                });
            }
            CHECK_EQ(table.advance(seconds), expected);
        }
        CHECK_EQ(table.burning(), model.size());
    }
}

SAMPLE("the example") {
    Candles table;
    CHECK(table.light(1, 10));
    table.draught(3);
    CHECK_EQ(table.next_out().value_or(-1), 4);
    CHECK_EQ(table.advance(3), Ids{});
    table.draught(1);
    CHECK_EQ(table.next_out().value_or(-1), 1);
    CHECK_EQ(table.advance(1), Ids{1});
    CHECK(!table.next_out());
}

SAMPLE("the exact moment decides the order, even within a second") {
    Candles table;
    table.draught(3);
    table.light(1, 11);
    table.light(2, 10);
    table.light(3, 12);
    table.light(4, 10);
    CHECK_EQ(table.advance(3), Ids{});
    CHECK_EQ(table.advance(1), (Ids{2, 4, 1, 3}));
}

TEST("nothing burns in still air") {
    Candles table;
    table.light(1, 2);
    table.advance(1);
    table.draught(0);
    CHECK(!table.next_out());
    CHECK(table.light(2, 1));
    CHECK_EQ(table.advance(trillion), Ids{});
    CHECK_EQ(table.burning(), 2);
    CHECK(!table.light(1, 5));
    table.draught(1);
    CHECK_EQ(table.next_out().value_or(-1), 1);
    CHECK_EQ(table.advance(1), (Ids{1, 2}));
}

TEST("a new rate replaces the old one, and applies to candles lit later") {
    Candles table;
    table.draught(2);
    table.draught(3);
    table.light(1, 9);
    CHECK_EQ(table.next_out().value_or(-1), 3);
    CHECK_EQ(table.advance(2), Ids{});
    CHECK_EQ(table.advance(1), Ids{1});
}

TEST("many small changes lose nothing") {
    Candles table;
    table.light(1, 7000);
    for (int i = 0; i < 1000; ++i) {
        CHECK_EQ(table.burning(), 1);
        table.draught(5);
        CHECK_EQ(table.advance(1), Ids{});
        table.draught(2);
        CHECK_EQ(table.advance(1).size(), i == 999 ? 1 : 0);
    }
}

TEST("the largest numbers") {
    Candles table;
    table.draught(1000);
    table.light(1, trillion);
    CHECK_EQ(table.next_out().value_or(-1), trillion / 1000);
    for (int i = 0; i < 900; ++i) CHECK_EQ(table.advance(trillion).size(), i == 0 ? 1 : 0);
    table.light(2, trillion);
    table.light(3, trillion - 1);
    CHECK_EQ(table.next_out().value_or(-1), trillion / 1000);
    CHECK_EQ(table.advance(trillion / 1000), (Ids{3, 2}));
}

TEST("random draughts match a simple model") {
    std::mt19937 rng(19);
    Candles table;
    struct Candle { std::uint64_t id; std::int64_t left; };
    std::vector<Candle> model;  // in the order they were lit
    std::int64_t rate = 1;
    for (int step = 0; step < 8000; ++step) {
        const auto kind = rng() % 6;
        if (kind < 3) {
            const std::uint64_t id = rng() % 80;
            const std::int64_t seconds = 1 + rng() % 60;
            const bool fresh = std::none_of(model.begin(), model.end(), [&](const Candle& c) { return c.id == id; });
            CHECK_EQ(table.light(id, seconds), fresh);
            if (fresh) model.push_back({id, seconds});
        } else if (kind < 4) {
            table.draught(rate = rng() % 8);
        } else {
            const std::int64_t seconds = rng() % 6;
            Ids expected;
            for (std::int64_t s = 0; s < seconds; ++s) {
                for (std::int64_t burned = 0; burned < rate; ++burned) {  // a little at a time
                    for (Candle& c : model) --c.left;
                    std::erase_if(model, [&](const Candle& c) {
                        if (c.left > 0) return false;
                        expected.push_back(c.id);
                        return true;
                    });
                }
            }
            CHECK_EQ(table.advance(seconds), expected);
        }
        CHECK_EQ(table.burning(), model.size());
        std::int64_t wait = -1;  // none
        if (rate > 0) for (const Candle& c : model) {
            std::int64_t s = 1;
            while (s * rate < c.left) ++s;
            if (wait < 0 || s < wait) wait = s;
        }
        CHECK_EQ(table.next_out().value_or(-1), wait);
    }
}

// Compares with one look at every candle.
PERF_TEST("200,000 burning candles don't slow a draught, a quiet visit, or lighting one more") {
    constexpr std::uint64_t n = 200'000;
    struct Candle { std::uint64_t id; std::int64_t left; };
    std::mt19937_64 rng(3);
    std::vector<Candle> all;
    Candles table;
    for (std::uint64_t i = 0; i < n; ++i) {
        const std::int64_t seconds = trillion / 2 + static_cast<std::int64_t>(rng() % (trillion / 2));
        all.push_back({i, seconds});
        table.light(i, seconds);
    }
    const double look_ns = jh::best_ns(20, [&] {
        std::size_t out = 0;
        for (Candle& c : all) out += --c.left <= 0;
        jh::do_not_optimize(out);
        jh::clobber();
    });
    constexpr int visits = 1000;
    const double visit_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < visits; ++i) {
            table.draught(1 + i % 3);
            jh::do_not_optimize(table.next_out());
            jh::do_not_optimize(table.advance(1).size());
        }
    }) / visits;
    std::uint64_t id = n;
    const double light_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < visits; ++i) jh::do_not_optimize(table.light(id++, trillion / 2 + static_cast<std::int64_t>(rng() % (trillion / 2))));
    }) / visits;
    jh::metric("one look at every candle", look_ns, "ns");
    jh::metric("a draught, next_out and a quiet visit", visit_ns, "ns");
    jh::metric("lighting one candle", light_ns, "ns");
    CHECK_MSG(visit_ns * 5 < look_ns, "a draught, next_out and a visit where nothing has gone out should together be at least 5 times faster than a look at every candle");
    CHECK_MSG(light_ns * 5 < look_ns, "lighting a candle should be at least 5 times faster than a look at every candle");
}
