#define JH_COUNT_ALLOCS
#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <random>
#include <string>
#include <vector>

namespace {
constexpr std::int64_t second = 1'000'000'000, day = 86'400 * second;

// A counter, and the time of every event, to check it against.
struct Checked {
    EventCounter events;
    std::vector<std::int64_t> all;

    explicit Checked(std::int64_t longest) : events(longest) {}
    void record(std::int64_t now, int times = 1) {
        for (int i = 0; i < times; ++i) events.record(now), all.push_back(now);
    }
    void check(std::int64_t now, std::int64_t window) {
        const auto truth = static_cast<std::uint64_t>(all.end() - std::upper_bound(all.begin(), all.end(), now - window));
        const std::uint64_t got = events.count(now, window), out = got > truth ? got - truth : truth - got;
        CHECK_MSG(out <= truth / 10, "count(" + std::to_string(now) + ", " + std::to_string(window) + ") gave " + std::to_string(got) + ", but the truth is " + std::to_string(truth) + ", and it can be at most 10% out");
    }
};
}

SAMPLE("small counts are still exact") {
    EventCounter events(100);
    events.record(5);
    events.record(12);
    CHECK_EQ(events.count(14, 10), 2);
    CHECK_EQ(events.count(15, 10), 1);
    CHECK_EQ(events.count(22, 10), 0);
}

SAMPLE("it fits in 8 KB, and never allocates") {
    CHECK_MSG(sizeof(EventCounter) <= 8192, "sizeof(EventCounter) is " + std::to_string(sizeof(EventCounter)) + ", and can be at most 8192");
    const std::size_t before = jh::alloc_count();
    EventCounter events(1'000'000);
    std::uint64_t sum = 0;
    for (std::int64_t t = 0; t < 100'000; ++t) {
        events.record(t);
        if (t % 1000 == 0) sum += events.count(t, 500);
    }
    jh::do_not_optimize(sum);
    CHECK_EQ(jh::alloc_count() - before, 0);
}

SAMPLE("two hundred events, one at a time") {
    Checked c(1000);
    for (std::int64_t t = 1; t <= 200; ++t) c.record(t);
    c.check(200, 200);
    c.check(200, 100);
    c.check(200, 9);
}

TEST("nothing has happened, or nothing lately") {
    EventCounter events(day);
    CHECK_EQ(events.count(0, 1), 0);
    CHECK_EQ(events.count(500, day), 0);
    for (int i = 0; i < 100'000; ++i) events.record(1000);
    CHECK_EQ(events.count(2000, 1000), 0);
    CHECK_EQ(events.count(2 * day, day), 0);
}

TEST("every window over steady traffic") {
    for (const std::int64_t n : {50, 777, 4096, 10'001}) {
        Checked c(day);
        for (std::int64_t t = 1; t <= n; ++t) c.record(t);
        for (std::int64_t window = 1; window <= n + 5; ++window) c.check(n, window);
    }
}

TEST("every window at every moment") {
    Checked c(2000);
    for (std::int64_t t = 1; t <= 700; ++t) {
        c.record(t);
        for (std::int64_t window = 1; window <= t; window += 1 + window / 40) c.check(t, window);
    }
}

TEST("a huge burst just outside the window") {
    for (const int after : {1, 3, 10, 50, 999, 20'000}) {
        Checked c(day);
        c.record(5 * second, 100'000);
        const std::int64_t start = 5 * second + 1;
        for (int i = 0; i < after; ++i) c.record(start + i);
        const std::int64_t now = start + after + 1000;
        c.check(now, now - 5 * second);      // the burst is out by one nanosecond
        c.check(now, now - 5 * second + 1);  // and now it's in
        c.check(now, now - start);
        c.check(now + second, now + second - 5 * second);
        c.check(now, day);
    }
}

TEST("the last microsecond and the last day") {
    Checked c(day);
    std::mt19937_64 rng(8);
    std::int64_t now = 3 * day;
    for (int i = 0; i < 300'000; ++i) c.record(now += rng() % (day / 200'000));
    for (int i = 0; i < 300; ++i) c.record(now += rng() % 20);
    for (std::int64_t window = 1; window < day; window += 1 + window / 8) c.check(now, window);
    c.check(now, day);
}

TEST("random bursts and silences") {
    std::mt19937_64 rng(21);
    for (int round = 0; round < 12; ++round) {
        Checked c(day);
        std::int64_t now = 0;
        for (int step = 0; step < 300; ++step) {
            now += std::int64_t{1} << rng() % 38;
            const int size = 1 << rng() % (round % 2 ? 12 : 5);
            const bool at_once = rng() % 2;
            for (int i = 0; i < size; ++i) c.record(at_once ? now : now += rng() % 50);
            for (int q = 0; q < 10; ++q) {
                // Often put the edge of the window right beside an event.
                const std::int64_t edge = c.all[c.all.size() - 1 - rng() % std::min<std::size_t>(c.all.size(), std::size_t{1} << rng() % 20)] - static_cast<std::int64_t>(rng() % 2);
                c.check(now, std::clamp<std::int64_t>(now - edge, 1, day));
                c.check(now, 1 + static_cast<std::int64_t>(rng() % (std::uint64_t{1} << rng() % 46)));
            }
        }
    }
}

TEST("three million events") {
    Checked c(day);
    std::mt19937_64 rng(4);
    std::int64_t now = 0;
    for (int i = 0; i < 3'000'000; ++i) c.record(now += rng() % 4);
    for (std::int64_t window = 1; window < 2 * now; window += 1 + window / 30) c.check(now, window);
}
