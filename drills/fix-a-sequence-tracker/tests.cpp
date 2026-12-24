#include "solution.hpp"
#include "harness.hpp"
#include <random>

static void expect(SequenceTracker& t, std::uint64_t first, std::uint16_t count,
                   std::uint64_t missing, int skip, int take, std::uint64_t next) {
    const Result r = t.on_packet(first, count);
    CHECK_EQ(r.missing, missing);
    CHECK_EQ(r.skip, skip);
    CHECK_EQ(r.take, take);
    CHECK_EQ(t.next(), next);
}

SAMPLE("the example") {
    SequenceTracker t(10);
    expect(t, 10, 3, 0, 0, 3, 13);
    expect(t, 11, 4, 0, 2, 2, 15);
    expect(t, 20, 1, 5, 0, 1, 21);
    expect(t, 23, 0, 2, 0, 0, 23);
}

SAMPLE("old packets change nothing") {
    SequenceTracker t(10);
    expect(t, 10, 5, 0, 0, 5, 15);
    expect(t, 10, 5, 0, 5, 0, 15);
    expect(t, 14, 1, 0, 1, 0, 15);
    expect(t, 11, 2, 0, 2, 0, 15);
}

TEST("heartbeats") {
    SequenceTracker t(1);
    expect(t, 1, 0, 0, 0, 0, 1);
    expect(t, 1, 4, 0, 0, 4, 5);
    expect(t, 3, 0, 0, 0, 0, 5);
    expect(t, 5, 0, 0, 0, 0, 5);
    expect(t, 9, 0, 4, 0, 0, 9);
    expect(t, 9, 0, 0, 0, 0, 9);
    expect(t, 9, 1, 0, 0, 1, 10);
}

TEST("a packet that covers more on both sides") {
    SequenceTracker t(100);
    expect(t, 50, 100, 0, 50, 50, 150);
    expect(t, 149, 2, 0, 1, 1, 151);
}

TEST("a late packet after its gap was reported is old") {
    SequenceTracker t(0);
    expect(t, 5, 2, 5, 0, 2, 7);
    expect(t, 0, 5, 0, 5, 0, 7);
    expect(t, 3, 6, 0, 4, 2, 9);
}

TEST("random packets: every message is counted exactly once") {
    std::mt19937 rng(9);
    SequenceTracker t(0);
    std::uint64_t accounted = 0;
    for (int i = 0; i < 100000; ++i) {
        const std::uint64_t before = t.next();
        const std::uint64_t first = before + rng() % 12 < 6 ? 0 : before + rng() % 12 - 6;
        const auto count = static_cast<std::uint16_t>(rng() % 10);
        const Result r = t.on_packet(first, count);
        CHECK_EQ(r.skip + r.take, count);
        accounted += r.missing + r.take;
        CHECK_EQ(t.next(), accounted);
        CHECK_EQ(t.next(), std::max<std::uint64_t>(before, first + count));
    }
}
