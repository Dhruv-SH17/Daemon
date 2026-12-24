#include "solution.hpp"
#include "harness.hpp"
#include <random>

static void check(const Decision& d, std::uint32_t skip, std::uint32_t apply) {
    CHECK_EQ(d.skip, skip);
    CHECK_EQ(d.apply, apply);
    CHECK_MSG(!d.gap, "reported a gap where there is none");
}
static void check(const Decision& d, std::uint32_t skip, std::uint32_t apply, std::uint64_t first, std::uint64_t last) {
    CHECK_EQ(d.skip, skip);
    CHECK_EQ(d.apply, apply);
    CHECK_MSG(d.gap.has_value(), "missed a gap");
    CHECK_EQ(d.gap->first, first);
    CHECK_EQ(d.gap->last, last);
}

SAMPLE("in order, then a partial overlap") {
    SequenceTracker t(1);
    check(t.on_packet(1, 3), 0, 3);
    CHECK_EQ(t.next_seq(), 4);
    check(t.on_packet(2, 4), 2, 2);
    CHECK_EQ(t.next_seq(), 6);
}

SAMPLE("gaps and heartbeats") {
    SequenceTracker t(6);
    check(t.on_packet(8, 1), 0, 1, 6, 7);
    CHECK_EQ(t.next_seq(), 9);
    check(t.on_packet(9, 0), 0, 0);
    check(t.on_packet(11, 0), 0, 0, 9, 10);
    CHECK_EQ(t.next_seq(), 11);
    check(t.on_packet(11, 0), 0, 0);  // only reported once
}

TEST("old packets are skipped whole and don't move the tracker") {
    SequenceTracker t(100);
    check(t.on_packet(10, 5), 5, 0);
    check(t.on_packet(95, 5), 5, 0);
    check(t.on_packet(50, 0), 0, 0);
    CHECK_EQ(t.next_seq(), 100);
    check(t.on_packet(95, 6), 5, 1);
    CHECK_EQ(t.next_seq(), 101);
}

TEST("very large sequence numbers and gaps") {
    const std::uint64_t big = UINT64_MAX - 100;
    SequenceTracker t(1);
    check(t.on_packet(big, 10), 0, 10, 1, big - 1);
    check(t.on_packet(1, 7), 7, 0);
    CHECK_EQ(t.next_seq(), big + 10);
}

TEST("matches a message-by-message model") {
    std::mt19937 rng(3);
    std::uint64_t next = 1000;
    SequenceTracker t(next);
    for (int i = 0; i < 20'000; ++i) {
        const std::uint64_t first = next - 8 + rng() % 12;
        const auto count = static_cast<std::uint32_t>(rng() % 9);
        std::uint32_t skip = 0, apply = 0;
        const bool gap = first > next;
        const std::uint64_t from = next;
        if (gap) next = first;
        for (std::uint64_t s = first; s < first + count; ++s) {
            if (s < next) ++skip;
            else { ++apply; ++next; }
        }
        const Decision d = t.on_packet(first, count);
        if (gap) check(d, skip, apply, from, first - 1);
        else check(d, skip, apply);
        CHECK_EQ(t.next_seq(), next);
    }
}
