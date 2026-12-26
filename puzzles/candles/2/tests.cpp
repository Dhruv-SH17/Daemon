#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>
#include <vector>

namespace {
using Ids = std::vector<std::uint64_t>;
constexpr std::int64_t trillion = 1'000'000'000'000;
}

SAMPLE("the example") {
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

// Compares with one look at every candle.
PERF_TEST("200,000 burning candles don't slow a quiet visit, or lighting one more") {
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
        for (int i = 0; i < visits; ++i) jh::do_not_optimize(table.advance(1).size());
    }) / visits;
    std::uint64_t id = n;
    const double light_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < visits; ++i) jh::do_not_optimize(table.light(id++, trillion / 2 + static_cast<std::int64_t>(rng() % (trillion / 2))));
    }) / visits;
    jh::metric("one look at every candle", look_ns, "ns");
    jh::metric("a visit where nothing has gone out", visit_ns, "ns");
    jh::metric("lighting one candle", light_ns, "ns");
    CHECK_MSG(visit_ns * 5 < look_ns, "a visit where nothing has gone out should be at least 5 times faster than a look at every candle");
    CHECK_MSG(light_ns * 5 < look_ns, "lighting a candle should be at least 5 times faster than a look at every candle");
}
