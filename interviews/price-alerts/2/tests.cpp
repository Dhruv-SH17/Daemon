#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <random>
#include <vector>

namespace {
using Ids = std::vector<std::uint64_t>;
}

SAMPLE("the example") {
    PriceAlerts alerts;
    CHECK(alerts.add(1, When::AtOrAbove, 105));
    CHECK(alerts.add(2, When::AtOrBelow, 95));
    CHECK_EQ(alerts.on_price(100), Ids{});
    CHECK_EQ(alerts.on_price(106), Ids{1});
    CHECK_EQ(alerts.on_price(106), Ids{});
    CHECK_EQ(alerts.size(), 1);
}

SAMPLE("ids come back in the order they were added") {
    PriceAlerts alerts;
    alerts.add(30, When::AtOrAbove, 104);
    alerts.add(10, When::AtOrAbove, 101);
    alerts.add(20, When::AtOrAbove, 103);
    alerts.add(40, When::AtOrBelow, 200);
    alerts.add(50, When::AtOrAbove, 105);
    CHECK_EQ(alerts.on_price(104), (Ids{30, 10, 20, 40}));
    CHECK_EQ(alerts.size(), 1);
}

TEST("the exact price fires in both directions") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, -5);
    alerts.add(2, When::AtOrBelow, -5);
    CHECK_EQ(alerts.on_price(-5), (Ids{1, 2}));
    CHECK_EQ(alerts.size(), 0);
}

TEST("an id is taken while it waits, and free once it has fired") {
    PriceAlerts alerts;
    CHECK(alerts.add(7, When::AtOrAbove, 100));
    CHECK(!alerts.add(7, When::AtOrBelow, 500));
    CHECK_EQ(alerts.size(), 1);
    CHECK_EQ(alerts.on_price(99), Ids{});
    CHECK_EQ(alerts.on_price(100), Ids{7});
    CHECK(alerts.add(7, When::AtOrBelow, 90));
    CHECK_EQ(alerts.on_price(100), Ids{});
    CHECK_EQ(alerts.on_price(90), Ids{7});
}

TEST("adding never fires, even past the level") {
    PriceAlerts alerts;
    CHECK_EQ(alerts.on_price(100), Ids{});
    CHECK(alerts.add(1, When::AtOrAbove, 50));
    CHECK_EQ(alerts.size(), 1);
    CHECK_EQ(alerts.on_price(100), Ids{1});
}

TEST("extreme prices") {
    constexpr auto lowest = std::numeric_limits<std::int64_t>::min(), highest = std::numeric_limits<std::int64_t>::max();
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, highest);
    alerts.add(2, When::AtOrBelow, lowest);
    CHECK_EQ(alerts.on_price(0), Ids{});
    CHECK_EQ(alerts.on_price(highest), Ids{1});
    CHECK_EQ(alerts.on_price(lowest), Ids{2});
}

SAMPLE("a cancelled alert never fires") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 105);
    alerts.add(2, When::AtOrAbove, 105);
    CHECK(alerts.cancel(1));
    CHECK(!alerts.cancel(1));
    CHECK(!alerts.cancel(99));
    CHECK_EQ(alerts.on_price(110), Ids{2});
    CHECK(!alerts.cancel(2));
    CHECK_EQ(alerts.size(), 0);
}

TEST("a cancelled id can be used again, at the back of the order") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 100);
    alerts.add(2, When::AtOrAbove, 100);
    CHECK(alerts.cancel(1));
    CHECK(alerts.add(1, When::AtOrBelow, 100));
    CHECK_EQ(alerts.on_price(100), (Ids{2, 1}));
    CHECK_EQ(alerts.on_price(100), Ids{});
}

TEST("random operations match a simple model") {
    std::mt19937 rng(11);
    PriceAlerts alerts;
    struct Alert { std::uint64_t id; When when; std::int64_t price; };
    std::vector<Alert> model;
    for (int step = 0; step < 6000; ++step) {
        const std::int64_t price = static_cast<std::int64_t>(rng() % 200) - 100;
        const std::uint64_t id = rng() % 150;
        const auto kind = rng() % 6;
        if (kind < 3) {
            const When when = price > static_cast<std::int64_t>(rng() % 60) - 30 ? When::AtOrAbove : When::AtOrBelow;
            const bool fresh = std::none_of(model.begin(), model.end(), [&](const Alert& a) { return a.id == id; });
            CHECK_EQ(alerts.add(id, when, price), fresh);
            if (fresh) model.push_back({id, when, price});
        } else if (kind < 4) {
            CHECK_EQ(alerts.cancel(id), std::erase_if(model, [&](const Alert& a) { return a.id == id; }) > 0);
        } else {
            Ids expected;
            std::erase_if(model, [&](const Alert& a) {
                const bool fires = a.when == When::AtOrAbove ? price / 3 >= a.price : price / 3 <= a.price;
                if (fires) expected.push_back(a.id);
                return fires;
            });
            CHECK_EQ(alerts.on_price(price / 3), expected);
        }
        CHECK_EQ(alerts.size(), model.size());
    }
}

// Compares with the scan that this replaces.
PERF_TEST("100,000 waiting alerts don't slow the trades, adds or cancels") {
    constexpr std::uint64_t n = 100'000;
    struct Alert { std::uint64_t id; bool above; std::int64_t price; };
    std::vector<Alert> scan;
    PriceAlerts alerts;
    for (std::uint64_t i = 0; i < n; ++i) {
        const bool above = i % 2;
        const std::int64_t price = above ? 1'000'000 + static_cast<std::int64_t>(i) : -1'000'000 - static_cast<std::int64_t>(i);
        scan.push_back({i, above, price});
        alerts.add(i, above ? When::AtOrAbove : When::AtOrBelow, price);
    }
    std::int64_t price = 0;
    const double scan_ns = jh::best_ns(20, [&] {
        ++price;
        std::size_t hits = 0;
        for (const Alert& a : scan) hits += a.above ? price >= a.price : price <= a.price;
        jh::do_not_optimize(hits);
    });
    constexpr int trades = 1000;
    const double trade_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < trades; ++i) jh::do_not_optimize(alerts.on_price(i).size());
    }) / trades;
    std::uint64_t id = n;
    const double change_ns = jh::best_ns(5, [&] {
        for (int i = 0; i < trades; ++i, ++id) {
            alerts.add(id, When::AtOrAbove, 1'050'000);
            alerts.cancel(id - n);
        }
    }) / trades;
    jh::metric("one scan of every alert", scan_ns, "ns");
    jh::metric("a trade that fires nothing", trade_ns, "ns");
    jh::metric("an add and a cancel", change_ns, "ns");
    CHECK_MSG(trade_ns * 5 < scan_ns, "a trade that fires nothing should be at least 5 times faster than a scan of every alert");
    CHECK_MSG(change_ns * 5 < scan_ns, "an add and a cancel should be at least 5 times faster than a scan of every alert");
}
