#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

SAMPLE("the example") {
    Throttle t(2, 1000);
    t.push(1, 100); t.push(2, 100); t.push(3, 100);
    CHECK(t.next(0) == (Message{Kind::New, 1, 100}));
    CHECK(t.next(600) == (Message{Kind::New, 2, 100}));
    CHECK(!t.next(999));
    CHECK_EQ(t.waiting(), 1);
    CHECK(t.next(1000) == (Message{Kind::New, 3, 100}));
    CHECK_EQ(t.waiting(), 0);
}

TEST("the limit holds across any stretch of time") {
    Throttle t(3, 100);
    for (std::uint64_t i = 0; i < 9; ++i) t.push(i, 100);
    for (int i = 0; i < 3; ++i) CHECK(t.next(99).has_value());
    CHECK_MSG(!t.next(100), "three were sent 1 ago, so a fourth is over the limit");
    CHECK(!t.next(198));
    CHECK(t.next(199).has_value());
}

TEST("asking when nothing is waiting uses none of the limit") {
    Throttle t(1, 100);
    CHECK(!t.next(0));
    CHECK(!t.next(10));
    t.push(5, 100);
    CHECK(t.next(10) == (Message{Kind::New, 5, 100}));
}

TEST("random calls never go over the limit, and never wait too long") {
    std::mt19937 rng(9);
    Throttle t(5, 50);
    std::vector<std::int64_t> sent;
    std::uint64_t pushed = 0, expected = 0;
    std::int64_t now = 0;
    for (int step = 0; step < 5000; ++step) {
        now += rng() % 9;
        if (rng() % 3 == 0) t.push(pushed++, 100);
        const auto recent = std::count_if(sent.begin(), sent.end(), [&](std::int64_t s) { return now - s < 50; });
        const auto got = t.next(now);
        CHECK_EQ(got.has_value(), recent < 5 && expected < pushed);
        if (!got) continue;
        CHECK(*got == (Message{Kind::New, expected, 100}));
        ++expected;
        sent.push_back(now);
    }
}

SAMPLE("cancels go before new orders") {
    Throttle t(10, 1000);
    t.push(1, 100); t.push(2, 100);
    CHECK(t.next(0) == (Message{Kind::New, 1, 100}));
    t.push(3, 100);
    CHECK(t.cancel(1));
    CHECK_EQ(t.waiting(), 3);
    CHECK(t.next(0) == (Message{Kind::Cancel, 1, 0}));
    CHECK(t.next(0) == (Message{Kind::New, 2, 100}));
    CHECK(t.cancel(2));
    CHECK(t.next(0) == (Message{Kind::Cancel, 2, 0}));
    CHECK(t.next(0) == (Message{Kind::New, 3, 100}));
}

SAMPLE("an order that hasn't left is dropped, and nothing is sent") {
    Throttle t(10, 1000);
    t.push(1, 100); t.push(2, 100); t.push(3, 100);
    CHECK(!t.cancel(2));
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::New, 1, 100}));
    CHECK(t.next(0) == (Message{Kind::New, 3, 100}));
    CHECK(!t.next(0));
}

TEST("a dropped id that's pushed again joins the back") {
    Throttle t(10, 1000);
    t.push(1, 100); t.push(2, 100);
    CHECK(!t.cancel(1));
    t.push(1, 100);
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::New, 2, 100}));
    CHECK(t.next(0) == (Message{Kind::New, 1, 100}));
    CHECK(!t.next(0));
    CHECK(t.cancel(1));
}

TEST("cancels keep their order, and count towards the limit") {
    Throttle t(2, 100);
    CHECK(t.cancel(9));
    CHECK(t.cancel(4));
    CHECK(t.cancel(7));
    CHECK(t.next(0) == (Message{Kind::Cancel, 9, 0}));
    CHECK(t.next(0) == (Message{Kind::Cancel, 4, 0}));
    CHECK(!t.next(99));
    CHECK(t.next(100) == (Message{Kind::Cancel, 7, 0}));
}

SAMPLE("a waiting order takes the new price and keeps its place") {
    Throttle t(10, 1000);
    t.push(1, 100);
    t.push(2, 200);
    t.replace(1, 101);
    t.replace(1, 102);
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::New, 1, 102}));
    CHECK(t.next(0) == (Message{Kind::New, 2, 200}));
    CHECK(!t.next(0));
}

SAMPLE("an order that has left gets one replace, with the last price") {
    Throttle t(10, 1000);
    t.push(1, 100);
    CHECK(t.next(0) == (Message{Kind::New, 1, 100}));
    t.replace(1, 101);
    t.push(2, 200);
    t.replace(1, 102);
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::Replace, 1, 102}));
    t.replace(1, 103);
    CHECK(t.next(0) == (Message{Kind::New, 2, 200}));
    CHECK(t.next(0) == (Message{Kind::Replace, 1, 103}));
}

TEST("a cancel drops a waiting replace, and is still sent") {
    Throttle t(10, 1000);
    t.push(1, 100);
    CHECK(t.next(0).has_value());
    t.push(2, 200);
    t.replace(1, 101);
    CHECK(t.cancel(1));
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::Cancel, 1, 0}));
    CHECK(t.next(0) == (Message{Kind::New, 2, 200}));
    CHECK(!t.next(0));
}

TEST("a cancel drops an order whose price changed before it left") {
    Throttle t(10, 1000);
    t.push(1, 100);
    t.replace(1, 101);
    CHECK(!t.cancel(1));
    CHECK_EQ(t.waiting(), 0);
    CHECK(!t.next(0));
}

TEST("random operations match a simple model") {
    std::mt19937 rng(21);
    Throttle t(4, 20);
    std::vector<Message> cancels, orders;
    std::vector<std::uint64_t> live;  // pushed and not cancelled
    std::vector<std::int64_t> sent;
    std::uint64_t id = 0;
    std::int64_t now = 0;
    for (int step = 0; step < 8000; ++step) {
        now += rng() % 4;
        const auto price = static_cast<std::int64_t>(rng() % 1000);
        const auto kind = rng() % 8;
        const std::size_t pick = live.empty() ? 0 : rng() % live.size();
        if (kind == 0 || live.empty()) {
            live.push_back(id);
            orders.push_back({Kind::New, id, price});
            t.push(id++, price);
        } else if (kind < 4) {
            t.replace(live[pick], price);
            const auto it = std::find_if(orders.begin(), orders.end(), [&](const Message& m) { return m.order == live[pick]; });
            if (it == orders.end()) orders.push_back({Kind::Replace, live[pick], price}); else it->price = price;
        } else if (kind == 4) {
            const std::uint64_t order = live[pick];
            const auto it = std::find_if(orders.begin(), orders.end(), [&](const Message& m) { return m.order == order; });
            const bool unsent = it != orders.end() && it->kind == Kind::New;
            if (it != orders.end()) orders.erase(it);
            if (!unsent) cancels.push_back({Kind::Cancel, order, 0});
            CHECK_EQ(t.cancel(order), !unsent);
            live.erase(live.begin() + static_cast<std::ptrdiff_t>(pick));
        }
        CHECK_EQ(t.waiting(), cancels.size() + orders.size());
        const auto recent = std::count_if(sent.begin(), sent.end(), [&](std::int64_t s) { return now - s < 20; });
        std::optional<Message> expected;
        if (recent < 4 && !(cancels.empty() && orders.empty())) {
            auto& from = cancels.empty() ? orders : cancels;
            expected = from.front();
            from.erase(from.begin());
            sent.push_back(now);
        }
        CHECK_MSG(t.next(now) == expected, "next returned the wrong message at step " + std::to_string(step));
    }
}

// Compares with one search through the queue.
PERF_TEST("100,000 waiting orders don't slow a cancel") {
    constexpr std::uint64_t n = 100'000;
    Throttle t(1, 1);
    std::vector<std::uint64_t> scan;
    for (std::uint64_t i = 0; i < n; ++i) {
        scan.push_back(i);
        t.push(i, 100);
    }
    const double scan_ns = jh::best_ns(20, [&] {
        std::uint64_t found = 0;
        for (std::uint64_t o : scan) {
            found += o == n;
            jh::do_not_optimize(found);
        }
    });
    constexpr std::uint64_t calls = 1000;
    std::uint64_t order = n / 2;  // from the middle, where a search is slow from either end
    const double cancel_ns = jh::best_ns(5, [&] {
        for (std::uint64_t i = 0; i < calls; ++i) {
            t.replace(order, 101);
            CHECK(!t.cancel(order++));
        }
    }) / static_cast<double>(calls);
    CHECK_EQ(t.waiting(), n - 5 * calls);
    jh::metric("a search of the queue", scan_ns, "ns");
    jh::metric("a replace and a cancel", cancel_ns, "ns");
    CHECK_MSG(cancel_ns * 10 < scan_ns, "a replace and a cancel should be at least 10 times faster than a search of the queue");
}
