#include "solution.hpp"
#include "harness.hpp"

using namespace std::chrono_literals;
using Time = StaleQuoteGuard::Time;

SAMPLE("the example") {
    Time t{};
    StaleQuoteGuard guard(100ms, [&] { return t; });
    guard.on_quote();
    t += 100ms;
    CHECK_EQ(guard.fresh(), true);
    t += 1ms;
    CHECK_EQ(guard.fresh(), false);
}

SAMPLE("not fresh before the first quote") {
    Time t{};
    StaleQuoteGuard guard(100ms, [&] { return t; });
    CHECK_EQ(guard.fresh(), false);
    t += 1h;
    CHECK_EQ(guard.fresh(), false);
}

TEST("a new quote makes it fresh again") {
    Time t{5s};
    StaleQuoteGuard guard(100ms, [&] { return t; });
    guard.on_quote();
    t += 1h;
    CHECK_EQ(guard.fresh(), false);
    guard.on_quote();
    CHECK_EQ(guard.fresh(), true);
    t += 50ms;
    guard.on_quote();
    t += 100ms;
    CHECK_EQ(guard.fresh(), true);
}

TEST("a nanosecond too old") {
    Time t{5s};
    StaleQuoteGuard guard(100ms, [&] { return t; });
    guard.on_quote();
    t += 100ms + 1ns;
    CHECK_EQ(guard.fresh(), false);
}

TEST("a time before the clock's zero") {
    Time t{-5s};
    StaleQuoteGuard guard(100ms, [&] { return t; });
    CHECK_EQ(guard.fresh(), false);
    guard.on_quote();
    CHECK_EQ(guard.fresh(), true);
}

TEST("uses steady_clock by default") {
    StaleQuoteGuard guard(1h);
    CHECK_EQ(guard.fresh(), false);
    guard.on_quote();
    CHECK_EQ(guard.fresh(), true);
    StaleQuoteGuard strict(0ms);
    strict.on_quote();
    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < 1ms) {}
    CHECK_EQ(strict.fresh(), false);
}
