#define JH_COUNT_ALLOCS
#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <span>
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

void check_merged(const EventCounter& merged, const std::vector<std::int64_t>& sorted, std::int64_t now, std::int64_t window) {
    const auto truth = static_cast<std::uint64_t>(sorted.end() - std::upper_bound(sorted.begin(), sorted.end(), now - window));
    EventCounter copy = merged;
    const std::uint64_t got = copy.count(now, window), out = got > truth ? got - truth : truth - got;
    CHECK_MSG(out <= truth / 4, "the merged count(" + std::to_string(now) + ", " + std::to_string(window) + ") gave " + std::to_string(got) + ", but the truth is " + std::to_string(truth) + ", and it can be at most 25% out");
}

// Several machines, and the time of every event on any of them.
struct Machines {
    std::vector<EventCounter> events;
    std::vector<std::int64_t> all;

    Machines(std::size_t n, std::int64_t longest) : events(n, EventCounter(longest)) {}
    void record(std::size_t machine, std::int64_t now) { events[machine].record(now), all.push_back(now); }

    // Windows of every size, and with an edge right beside events of every age.
    void check(std::int64_t now, std::int64_t longest) {
        std::sort(all.begin(), all.end());
        const EventCounter merged = EventCounter::merge(events);
        for (std::int64_t window = 1; window < longest; window += 1 + window / 20) check_merged(merged, all, now, window);
        check_merged(merged, all, now, longest);
        for (std::size_t back = 1; back <= all.size(); back += 1 + back / 30) {
            const std::int64_t at = all[all.size() - back];
            for (const std::int64_t edge : {at, at - 1}) check_merged(merged, all, now, std::clamp<std::int64_t>(now - edge, 1, longest));
        }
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

SAMPLE("two machines") {
    std::vector<EventCounter> machines(2, EventCounter(100));
    machines[0].record(10);
    machines[1].record(20);
    machines[0].record(30);
    EventCounter merged = EventCounter::merge(machines);
    CHECK_EQ(merged.count(30, 100), 3);
    CHECK_EQ(merged.count(30, 20), 2);
    CHECK_EQ(merged.count(30, 10), 1);
    CHECK_EQ(machines[0].count(30, 100), 2);
}

TEST("merging gives back what it allocates") {
    std::vector<EventCounter> machines(100, EventCounter(day));
    for (std::int64_t t = 0; t < 200'000; ++t) machines[static_cast<std::size_t>(t * 7 % 100)].record(t);
    const std::size_t live = jh::alloc_count() - jh::free_count();
    EventCounter merged = EventCounter::merge(machines);
    CHECK_EQ(jh::alloc_count() - jh::free_count(), live);
    const std::size_t before = jh::alloc_count();
    jh::do_not_optimize(merged.count(200'000, 1000));
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("one machine, and empty machines") {
    CHECK_EQ(EventCounter::merge(std::vector<EventCounter>(1, EventCounter(day))).count(5, 5), 0);
    CHECK_EQ(EventCounter::merge(std::vector<EventCounter>(100, EventCounter(day))).count(5, 5), 0);
    Machines one(1, day), middle(9, day);
    for (std::int64_t t = 1; t <= 30'000; ++t) one.record(0, t * 3), middle.record(4, t * 3);
    one.check(90'000, day);
    middle.check(90'000, day);
}

TEST("a hundred machines with a little traffic each") {
    for (const int each : {1, 7, 20, 33, 300}) {
        Machines m(100, day);
        std::int64_t now = 0;
        for (int i = 0; i < each; ++i)
            for (std::size_t k = 0; k < 100; ++k) m.record(k, ++now);
        m.check(now, day);
    }
}

TEST("a hundred machines, one after the other") {
    for (const bool forwards : {true, false}) {
        Machines m(100, day);
        for (std::size_t k = 0; k < 100; ++k)
            for (std::int64_t i = 1; i <= 500; ++i) m.record(k, static_cast<std::int64_t>(forwards ? k : 99 - k) * second + i);
        m.check(100 * second, day);
    }
}

TEST("one busy machine among quiet ones") {
    Machines m(50, day);
    std::mt19937_64 rng(6);
    for (std::size_t k = 1; k < 50; ++k) {
        std::int64_t now = 0;
        for (int i = 0; i < 40; ++i) m.record(k, now += rng() % 50'000);
    }
    for (std::int64_t t = 1; t <= 500'000; ++t) m.record(0, t * 2);
    m.check(3'000'000, day);
}

TEST("bursts that end just outside the window") {
    Machines m(100, day);
    for (std::size_t k = 0; k < 100; ++k) {
        for (int i = 0; i < 3000; ++i) m.record(k, 5 * second);
        for (std::size_t i = 0; i <= k % 7; ++i) m.record(k, 5 * second + 1 + static_cast<std::int64_t>(k + i));
    }
    m.check(6 * second, day);
}

TEST("random machines") {
    std::mt19937_64 rng(33);
    for (int round = 0; round < 12; ++round) {
        const std::size_t n = 2 + rng() % 60;
        Machines m(n, day);
        std::int64_t latest = 0;
        for (std::size_t k = 0; k < n; ++k) {
            std::int64_t now = static_cast<std::int64_t>(rng() % second);
            const int bursts = static_cast<int>(rng() % 40);
            for (int b = 0; b < bursts; ++b) {
                now += std::int64_t{1} << rng() % 36;
                const int size = 1 << rng() % 10;
                const std::uint64_t spread = rng() % 2 ? 1 : 1 + rng() % 1'000'000;
                for (int i = 0; i < size; ++i) m.record(k, now += rng() % spread);
            }
            latest = std::max(latest, now);
        }
        m.check(latest + static_cast<std::int64_t>(rng() % 1000), day);
    }
}

// Every machine has seen one event at each time from 1 to n.
PERF_TEST("merging doesn't slow down with the number of events") {
    double ns[2] = {};
    const std::int64_t sizes[2] = {30'000, 3'000'000};
    for (int s = 0; s < 2; ++s) {
        const std::int64_t n = sizes[s];
        EventCounter one(day);
        for (std::int64_t t = 1; t <= n; ++t) one.record(t);
        const std::vector<EventCounter> machines(100, one);
        ns[s] = jh::best_ns(3, [&] { jh::do_not_optimize(EventCounter::merge(machines)); });
        EventCounter merged = EventCounter::merge(machines);
        for (std::int64_t window = 1; window <= n; window += 1 + window / 50) {
            const double truth = 100.0 * static_cast<double>(window), got = static_cast<double>(merged.count(n, window));
            CHECK_MSG(std::abs(got - truth) <= truth / 4, "with " + std::to_string(100 * n) + " events, the merged count(" + std::to_string(n) + ", " + std::to_string(window) + ") gave " + jh::show(got) + ", but the truth is " + jh::show(truth) + ", and it can be at most 25% out");
        }
    }
    jh::metric("merging 3 million events", ns[0] / 1e6, "ms");
    jh::metric("merging 300 million events", ns[1] / 1e6, "ms");
    CHECK_MSG(ns[1] < 20 * ns[0], "merging 100 times as many events took " + jh::show(ns[1] / ns[0]) + " times as long, and it should take less than 20 times");
}
