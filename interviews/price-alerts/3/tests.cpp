#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <functional>
#include <limits>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace {
using Ids = std::vector<std::uint64_t>;

Ids fire(PriceAlerts& alerts, std::int64_t price) {
    Ids ids;
    alerts.on_price(price, [&](std::uint64_t id) { ids.push_back(id); });
    return ids;
}
}

SAMPLE("the example") {
    PriceAlerts alerts;
    CHECK(alerts.add(1, When::AtOrAbove, 105));
    CHECK(alerts.add(2, When::AtOrBelow, 95));
    CHECK_EQ(fire(alerts, 100), Ids{});
    CHECK_EQ(fire(alerts, 106), Ids{1});
    CHECK_EQ(fire(alerts, 106), Ids{});
    CHECK_EQ(alerts.size(), 1);
}

SAMPLE("ids come back in the order they were added") {
    PriceAlerts alerts;
    alerts.add(30, When::AtOrAbove, 104);
    alerts.add(10, When::AtOrAbove, 101);
    alerts.add(20, When::AtOrAbove, 103);
    alerts.add(40, When::AtOrBelow, 200);
    alerts.add(50, When::AtOrAbove, 105);
    CHECK_EQ(fire(alerts, 104), (Ids{30, 10, 20, 40}));
    CHECK_EQ(alerts.size(), 1);
}

TEST("the exact price fires in both directions") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, -5);
    alerts.add(2, When::AtOrBelow, -5);
    CHECK_EQ(fire(alerts, -5), (Ids{1, 2}));
    CHECK_EQ(alerts.size(), 0);
}

TEST("an id is taken while it waits, and free once it has fired") {
    PriceAlerts alerts;
    CHECK(alerts.add(7, When::AtOrAbove, 100));
    CHECK(!alerts.add(7, When::AtOrBelow, 500));
    CHECK_EQ(alerts.size(), 1);
    CHECK_EQ(fire(alerts, 99), Ids{});
    CHECK_EQ(fire(alerts, 100), Ids{7});
    CHECK(alerts.add(7, When::AtOrBelow, 90));
    CHECK_EQ(fire(alerts, 100), Ids{});
    CHECK_EQ(fire(alerts, 90), Ids{7});
}

TEST("adding never fires, even past the level") {
    PriceAlerts alerts;
    CHECK_EQ(fire(alerts, 100), Ids{});
    CHECK(alerts.add(1, When::AtOrAbove, 50));
    CHECK_EQ(alerts.size(), 1);
    CHECK_EQ(fire(alerts, 100), Ids{1});
}

TEST("extreme prices") {
    constexpr auto lowest = std::numeric_limits<std::int64_t>::min(), highest = std::numeric_limits<std::int64_t>::max();
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, highest);
    alerts.add(2, When::AtOrBelow, lowest);
    CHECK_EQ(fire(alerts, 0), Ids{});
    CHECK_EQ(fire(alerts, highest), Ids{1});
    CHECK_EQ(fire(alerts, lowest), Ids{2});
}

SAMPLE("a cancelled alert never fires") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 105);
    alerts.add(2, When::AtOrAbove, 105);
    CHECK(alerts.cancel(1));
    CHECK(!alerts.cancel(1));
    CHECK(!alerts.cancel(99));
    CHECK_EQ(fire(alerts, 110), Ids{2});
    CHECK(!alerts.cancel(2));
    CHECK_EQ(alerts.size(), 0);
}

TEST("a cancelled id can be used again, at the back of the order") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 100);
    alerts.add(2, When::AtOrAbove, 100);
    CHECK(alerts.cancel(1));
    CHECK(alerts.add(1, When::AtOrBelow, 100));
    CHECK_EQ(fire(alerts, 100), (Ids{2, 1}));
    CHECK_EQ(fire(alerts, 100), Ids{});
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
            CHECK_EQ(fire(alerts, price / 3), expected);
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
        for (int i = 0; i < trades; ++i) jh::do_not_optimize(fire(alerts, i).size());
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

SAMPLE("a call can add the same alert again") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 100);
    int calls = 0;
    const auto again = [&](std::uint64_t id) {
        ++calls;
        CHECK(!alerts.cancel(id));
        CHECK_EQ(alerts.size(), 0);
        CHECK(alerts.add(id, When::AtOrAbove, 100));
    };
    alerts.on_price(100, again);
    CHECK_EQ(calls, 1);
    CHECK_EQ(alerts.size(), 1);
    alerts.on_price(100, again);
    CHECK_EQ(calls, 2);
}

TEST("what fires is decided before the first call") {
    PriceAlerts alerts;
    for (std::uint64_t id : {1, 2, 3}) alerts.add(id, When::AtOrAbove, 100);
    Ids fired;
    alerts.on_price(100, [&](std::uint64_t id) {
        fired.push_back(id);
        if (id != 1) return;
        CHECK_EQ(alerts.size(), 0);
        CHECK(!alerts.cancel(3));
        CHECK(alerts.add(2, When::AtOrBelow, 500));
    });
    CHECK_EQ(fired, (Ids{1, 2, 3}));
    CHECK_EQ(fire(alerts, 100), Ids{2});
}

TEST("a trade inside a call fires what was added there") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 100);
    Ids inner;
    alerts.on_price(100, [&](std::uint64_t) {
        alerts.add(2, When::AtOrBelow, 50);
        inner = fire(alerts, 50);
    });
    CHECK_EQ(inner, Ids{2});
}

TEST("a call can wait for another thread that uses the alerts") {
    PriceAlerts alerts;
    alerts.add(1, When::AtOrAbove, 100);
    alerts.on_price(100, [&](std::uint64_t) {
        std::thread other([&] {
            CHECK(alerts.add(2, When::AtOrAbove, 200));
            CHECK_EQ(alerts.size(), 1);
        });
        other.join();
    });
    CHECK_EQ(alerts.size(), 1);
}

THREAD_TEST("every alert ends exactly once, fired or cancelled") {
    constexpr std::uint64_t per_thread = 1500;
    PriceAlerts alerts;
    std::vector<std::atomic<int>> fired(2 * per_thread), cancelled(2 * per_thread);
    const auto count = [&](std::uint64_t id) { fired[id].fetch_add(1, std::memory_order_relaxed); };
    std::atomic<int> adding{2};
    std::vector<std::thread> threads;
    for (std::uint64_t t = 0; t < 2; ++t) {
        threads.emplace_back([&, t] {
            std::mt19937 rng(static_cast<unsigned>(t) + 1);
            for (std::uint64_t i = 0; i < per_thread; ++i) {
                const std::uint64_t id = t * per_thread + i;
                CHECK(alerts.add(id, rng() % 2 ? When::AtOrAbove : When::AtOrBelow, static_cast<std::int64_t>(rng() % 100)));
                const std::uint64_t old = t * per_thread + rng() % (i + 1);
                if (alerts.cancel(old)) cancelled[old].fetch_add(1, std::memory_order_relaxed);
            }
            adding.fetch_sub(1);
        });
        threads.emplace_back([&, t] {
            std::mt19937 rng(static_cast<unsigned>(t) + 10);
            while (adding.load() > 0) {
                alerts.on_price(static_cast<std::int64_t>(rng() % 100), count);
                CHECK(alerts.size() <= 2 * per_thread);
            }
        });
    }
    for (auto& t : threads) t.join();
    alerts.on_price(1000, count);
    alerts.on_price(-1000, count);
    CHECK_EQ(alerts.size(), 0);
    for (std::uint64_t id = 0; id < fired.size(); ++id) {
        const int ends = fired[id].load() + cancelled[id].load();
        CHECK_MSG(ends == 1, "alert " + std::to_string(id) + " fired " + std::to_string(fired[id].load()) + " times and was cancelled " + std::to_string(cancelled[id].load()) + " times");
    }
}
