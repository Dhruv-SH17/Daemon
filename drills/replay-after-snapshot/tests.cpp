#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Seqs = std::vector<std::uint64_t>;
static Seqs seqs(const std::vector<Update>& v) {
    Seqs s;
    for (const auto& u : v) {
        s.push_back(u.seq);
        CHECK_EQ(u.value, static_cast<int>(u.seq * 10));
    }
    return s;
}

SAMPLE("skips what the snapshot includes") {
    const auto r = replay(5, {{7, 70}, {5, 50}, {6, 60}, {7, 70}});
    CHECK(r.has_value());
    CHECK_EQ(seqs(*r), (Seqs{6, 7}));
}

SAMPLE("a gap, and nothing to do") {
    CHECK(!replay(5, {{7, 70}, {8, 80}}));
    const auto r = replay(9, {{7, 70}, {8, 80}});
    CHECK(r.has_value());
    CHECK(r->empty());
}

TEST("edge cases") {
    CHECK(replay(5, {}).has_value());
    CHECK(replay(5, {})->empty());
    CHECK(replay(5, {{5, 50}})->empty());
    CHECK_EQ(seqs(*replay(0, {{1, 10}})), (Seqs{1}));
    CHECK(!replay(0, {{2, 20}}));
    CHECK(!replay(5, {{6, 60}, {8, 80}}));  // a gap in the middle
    CHECK_EQ(seqs(*replay(5, {{8, 80}, {6, 60}, {7, 70}, {3, 30}, {6, 60}})), (Seqs{6, 7, 8}));
}

TEST("random buffers") {
    std::mt19937 rng(1);
    for (int round = 0; round < 5000; ++round) {
        const std::uint64_t snap = rng() % 10;
        std::vector<Update> buf;
        bool have[16] = {};
        for (std::size_t i = rng() % 20; i > 0; --i) {
            const std::uint64_t s = 1 + rng() % 15;
            buf.push_back({s, static_cast<int>(s * 10)});
            have[s] = true;
        }
        Seqs want;
        bool gap = false, usable = true;
        for (std::uint64_t s = snap + 1; s < 16; ++s) {
            if (!have[s]) gap = true;
            else if (gap) usable = false;
            else want.push_back(s);
        }
        const auto r = replay(snap, buf);
        CHECK_EQ(r.has_value(), usable);
        if (r) CHECK_EQ(seqs(*r), want);
    }
}
