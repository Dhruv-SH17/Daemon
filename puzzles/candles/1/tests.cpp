#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>
#include <vector>

namespace {
using Ids = std::vector<std::uint64_t>;
}

SAMPLE("the example") {
    Candles table;
    CHECK(table.light(1, 2));
    CHECK(table.light(2, 1));
    CHECK_EQ(table.burning(), 2);
    CHECK_EQ(table.tick(), Ids{2});
    CHECK_EQ(table.burning(), 1);
    CHECK_EQ(table.tick(), Ids{1});
    CHECK_EQ(table.burning(), 0);
    CHECK_EQ(table.tick(), Ids{});
}

SAMPLE("candles that go out together come back in the order they were lit") {
    Candles table;
    table.light(30, 2);
    table.light(10, 1);
    table.light(20, 2);
    table.light(5, 2);
    CHECK_EQ(table.tick(), Ids{10});
    CHECK_EQ(table.tick(), (Ids{30, 20, 5}));
}

TEST("a candle that burns for 3 seconds goes out on the third tick") {
    Candles table;
    CHECK_EQ(table.tick(), Ids{});
    table.light(1, 3);
    CHECK_EQ(table.tick(), Ids{});
    CHECK_EQ(table.tick(), Ids{});
    CHECK_EQ(table.burning(), 1);
    CHECK_EQ(table.tick(), Ids{1});
}

TEST("an id is taken while its candle burns, and free afterwards") {
    Candles table;
    CHECK(table.light(7, 1));
    CHECK(!table.light(7, 50));
    CHECK_EQ(table.burning(), 1);
    CHECK_EQ(table.tick(), Ids{7});
    CHECK(table.light(7, 2));
    CHECK_EQ(table.tick(), Ids{});
    CHECK_EQ(table.tick(), Ids{7});
}

TEST("random candles match a simple model") {
    std::mt19937 rng(5);
    Candles table;
    struct Candle { std::uint64_t id; int out_at; };
    std::vector<Candle> model;
    int now = 0;
    for (int step = 0; step < 5000; ++step) {
        if (rng() % 3) {
            const std::uint64_t id = rng() % 60;
            const int seconds = 1 + static_cast<int>(rng() % 12);
            const bool fresh = std::none_of(model.begin(), model.end(), [&](const Candle& c) { return c.id == id; });
            CHECK_EQ(table.light(id, seconds), fresh);
            if (fresh) model.push_back({id, now + seconds});
        } else {
            ++now;
            Ids expected;
            for (const Candle& c : model) if (c.out_at == now) expected.push_back(c.id);
            std::erase_if(model, [&](const Candle& c) { return c.out_at == now; });
            CHECK_EQ(table.tick(), expected);
        }
        CHECK_EQ(table.burning(), model.size());
    }
}
