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
    CHECK(t.next(0) == 1u);
    CHECK(t.next(600) == 2u);
    CHECK(!t.next(999));
    CHECK_EQ(t.waiting(), 1);
    CHECK(t.next(1000) == 3u);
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
    CHECK(t.next(10) == 5u);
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
        CHECK(*got == expected);
        ++expected;
        sent.push_back(now);
    }
}
