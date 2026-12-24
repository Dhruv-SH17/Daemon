#include "solution.hpp"
#include "harness.hpp"
#include <random>

static std::string states(const MesiLine& l, int cores) {
    std::string s;
    for (int i = 0; i < cores; ++i) {
        switch (l.state(i)) {
            case State::Modified: s += 'M'; break;
            case State::Exclusive: s += 'E'; break;
            case State::Shared: s += 'S'; break;
            case State::Invalid: s += 'I'; break;
        }
    }
    return s;
}

SAMPLE("two cores take turns") {
    MesiLine l(2);
    CHECK_EQ(states(l, 2), "II");
    l.read(0);
    CHECK_EQ(states(l, 2), "EI");
    l.write(0);
    CHECK_EQ(states(l, 2), "MI");
    CHECK_EQ(l.invalidations(), 0);
    l.read(1);
    CHECK_EQ(states(l, 2), "SS");
    CHECK_EQ(l.writebacks(), 1);
    l.write(1);
    CHECK_EQ(states(l, 2), "IM");
    CHECK_EQ(l.invalidations(), 1);
    CHECK_EQ(l.writebacks(), 1);
}

TEST("a write invalidates every reader") {
    MesiLine l(4);
    for (int i = 0; i < 4; ++i) l.read(i);
    CHECK_EQ(states(l, 4), "SSSS");
    l.write(2);
    CHECK_EQ(states(l, 4), "IIMI");
    CHECK_EQ(l.invalidations(), 3);
    CHECK_EQ(l.writebacks(), 0);
}

TEST("false sharing: alternate writes bounce the line") {
    MesiLine l(2);
    for (int i = 0; i < 100; ++i) l.write(i % 2);
    CHECK_EQ(states(l, 2), "IM");
    CHECK_EQ(l.invalidations(), 99);
    CHECK_EQ(l.writebacks(), 99);
}

TEST("repeated hits change nothing") {
    MesiLine l(3);
    l.write(1);
    for (int i = 0; i < 5; ++i) { l.read(1); l.write(1); }
    CHECK_EQ(states(l, 3), "IMI");
    CHECK_EQ(l.writebacks() + l.invalidations(), 0);
}

TEST("evictions") {
    MesiLine l(3);
    l.evict(0);
    CHECK_EQ(l.writebacks(), 0);
    l.write(0);
    l.evict(0);
    CHECK_EQ(states(l, 3), "III");
    CHECK_EQ(l.writebacks(), 1);
    l.read(1);
    CHECK_EQ(states(l, 3), "IEI");
    l.read(2);
    l.evict(1);
    CHECK_EQ(states(l, 3), "IIS");  // the last copy doesn't know that it's alone
    l.write(2);
    CHECK_EQ(l.invalidations(), 0);
}

TEST("random operations keep the MESI invariant") {
    std::mt19937 rng(3);
    MesiLine l(4);
    int dirty_losses = 0;
    for (int i = 0; i < 20000; ++i) {
        const int core = static_cast<int>(rng() % 4), op = static_cast<int>(rng() % 5);
        const std::string before = states(l, 4);
        if (op < 2) l.read(core); else if (op < 4) l.write(core); else l.evict(core);
        const std::string after = states(l, 4);
        int owners = 0, copies = 0;
        for (char s : after) { owners += s == 'M' || s == 'E'; copies += s != 'I'; }
        CHECK_MSG(owners == 0 || copies == 1, "an M or E copy exists beside another copy: " + after);
        for (std::size_t c = 0; c < 4; ++c) dirty_losses += before[c] == 'M' && after[c] != 'M';
        CHECK_EQ(l.writebacks(), dirty_losses);
    }
}
