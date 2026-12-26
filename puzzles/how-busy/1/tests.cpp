#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>
#include <string>
#include <vector>

// From the address sanitizer, which the functional tests run under: the bytes on the heap now.
extern "C" std::size_t __sanitizer_get_current_allocated_bytes() __attribute__((weak));

SAMPLE("the example") {
    EventCounter events(100);
    events.record(5);
    events.record(12);
    CHECK_EQ(events.count(14, 10), 2);
}

SAMPLE("an event exactly as old as the window is out") {
    EventCounter events(100);
    events.record(5);
    CHECK_EQ(events.count(14, 10), 1);
    CHECK_EQ(events.count(15, 10), 0);
    CHECK_EQ(events.count(15, 11), 1);
}

TEST("nothing has happened") {
    EventCounter events(1000);
    CHECK_EQ(events.count(0, 1), 0);
    CHECK_EQ(events.count(500, 1000), 0);
}

TEST("events at the same time all count") {
    EventCounter events(50);
    for (int i = 0; i < 7; ++i) events.record(20);
    CHECK_EQ(events.count(20, 1), 7);
    CHECK_EQ(events.count(21, 1), 0);
    CHECK_EQ(events.count(69, 50), 7);
    CHECK_EQ(events.count(70, 50), 0);
}

TEST("a short window doesn't spoil a longer one asked later") {
    EventCounter events(1000);
    for (std::int64_t t = 0; t < 500; ++t) events.record(t);
    CHECK_EQ(events.count(499, 10), 10);
    CHECK_EQ(events.count(499, 1000), 500);
    CHECK_EQ(events.count(499, 100), 100);
}

TEST("very large times") {
    constexpr std::int64_t late = 1'000'000'000'000'000'000, day = 86'400'000'000'000;
    EventCounter events(day);
    events.record(late - day);
    events.record(late - day + 1);
    events.record(late);
    CHECK_EQ(events.count(late, day), 2);
    CHECK_EQ(events.count(late, 1), 1);
}

TEST("random events match a plain list") {
    std::mt19937 rng(3);
    constexpr std::int64_t longest = 400;
    EventCounter events(longest);
    std::vector<std::int64_t> all;
    std::int64_t now = 0;
    for (int step = 0; step < 20'000; ++step) {
        if (rng() % 3 == 0) now += rng() % 8;
        if (rng() % 500 == 0) now += 300;
        if (rng() % 4) {
            events.record(now);
            all.push_back(now);
        } else {
            const std::int64_t window = 1 + static_cast<std::int64_t>(rng() % longest);
            const auto expected = all.end() - std::upper_bound(all.begin(), all.end(), now - window);
            CHECK_EQ(events.count(now, window), expected);
        }
    }
}

TEST("memory doesn't grow for ever, even if nobody asks") {
    const auto bytes = [] { return __sanitizer_get_current_allocated_bytes ? __sanitizer_get_current_allocated_bytes() : 0; };
    const std::size_t before = bytes();
    EventCounter events(100);
    for (std::int64_t t = 0; t < 1'000'000; ++t) events.record(t);
    const std::size_t after = bytes(), grown = after > before ? after - before : 0;
    CHECK_MSG(grown < 1'000'000, "after a million events, with 100 in the longest window, " + std::to_string(grown) + " bytes are still in use");
    CHECK_EQ(events.count(999'999, 100), 100);
}
