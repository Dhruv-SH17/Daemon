#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

SAMPLE("the example") {
    Throttle t(2, 1000);
    t.push(1); t.push(2); t.push(3);
    CHECK(t.next(0) == (Message{Kind::New, 1}));
    CHECK(t.next(600) == (Message{Kind::New, 2}));
    CHECK(!t.next(999));
    CHECK_EQ(t.waiting(), 1);
    CHECK(t.next(1000) == (Message{Kind::New, 3}));
    CHECK_EQ(t.waiting(), 0);
}

TEST("the limit holds across any stretch of time") {
    Throttle t(3, 100);
    for (std::uint64_t i = 0; i < 9; ++i) t.push(i);
    for (int i = 0; i < 3; ++i) CHECK(t.next(99).has_value());
    CHECK_MSG(!t.next(100), "three were sent 1 ago, so a fourth is over the limit");
    CHECK(!t.next(198));
    CHECK(t.next(199).has_value());
}

TEST("asking when nothing is waiting uses none of the limit") {
    Throttle t(1, 100);
    CHECK(!t.next(0));
    CHECK(!t.next(10));
    t.push(5);
    CHECK(t.next(10) == (Message{Kind::New, 5}));
}

TEST("random calls never go over the limit, and never wait too long") {
    std::mt19937 rng(9);
    Throttle t(5, 50);
    std::vector<std::int64_t> sent;
    std::uint64_t pushed = 0, expected = 0;
    std::int64_t now = 0;
    for (int step = 0; step < 5000; ++step) {
        now += rng() % 9;
        if (rng() % 3 == 0) t.push(pushed++);
        const auto recent = std::count_if(sent.begin(), sent.end(), [&](std::int64_t s) { return now - s < 50; });
        const auto got = t.next(now);
        CHECK_EQ(got.has_value(), recent < 5 && expected < pushed);
        if (!got) continue;
        CHECK(*got == (Message{Kind::New, expected}));
        ++expected;
        sent.push_back(now);
    }
}

SAMPLE("cancels go before new orders") {
    Throttle t(10, 1000);
    t.push(1); t.push(2);
    CHECK(t.next(0) == (Message{Kind::New, 1}));
    t.push(3);
    CHECK(t.cancel(1));
    CHECK_EQ(t.waiting(), 3);
    CHECK(t.next(0) == (Message{Kind::Cancel, 1}));
    CHECK(t.next(0) == (Message{Kind::New, 2}));
    CHECK(t.cancel(2));
    CHECK(t.next(0) == (Message{Kind::Cancel, 2}));
    CHECK(t.next(0) == (Message{Kind::New, 3}));
}

SAMPLE("an order that hasn't left is dropped, and nothing is sent") {
    Throttle t(10, 1000);
    t.push(1); t.push(2); t.push(3);
    CHECK(!t.cancel(2));
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::New, 1}));
    CHECK(t.next(0) == (Message{Kind::New, 3}));
    CHECK(!t.next(0));
}

TEST("a dropped id that's pushed again joins the back") {
    Throttle t(10, 1000);
    t.push(1); t.push(2);
    CHECK(!t.cancel(1));
    t.push(1);
    CHECK_EQ(t.waiting(), 2);
    CHECK(t.next(0) == (Message{Kind::New, 2}));
    CHECK(t.next(0) == (Message{Kind::New, 1}));
    CHECK(!t.next(0));
    CHECK(t.cancel(1));
}

TEST("cancels keep their order, and count towards the limit") {
    Throttle t(2, 100);
    CHECK(t.cancel(9));
    CHECK(t.cancel(4));
    CHECK(t.cancel(7));
    CHECK(t.next(0) == (Message{Kind::Cancel, 9}));
    CHECK(t.next(0) == (Message{Kind::Cancel, 4}));
    CHECK(!t.next(99));
    CHECK(t.next(100) == (Message{Kind::Cancel, 7}));
}

// Compares with one search through the queue.
PERF_TEST("100,000 waiting orders don't slow a cancel") {
    constexpr std::uint64_t n = 100'000;
    Throttle t(1, 1);
    std::vector<std::uint64_t> scan;
    for (std::uint64_t i = 0; i < n; ++i) {
        scan.push_back(i);
        t.push(i);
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
            CHECK(!t.cancel(order++));
        }
    }) / static_cast<double>(calls);
    CHECK_EQ(t.waiting(), n - 5 * calls);
    jh::metric("a search of the queue", scan_ns, "ns");
    jh::metric("a cancel", cancel_ns, "ns");
    CHECK_MSG(cancel_ns * 10 < scan_ns, "a cancel should be at least 10 times faster than a search of the queue");
}
