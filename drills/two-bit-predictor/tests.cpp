#include "solution.hpp"
#include "harness.hpp"

using Trace = std::vector<Branch>;

SAMPLE("mostly taken") {
    const Trace t{{8, true}, {8, true}, {8, true}, {8, true}, {8, false}, {8, true}};
    CHECK_EQ(mispredictions(t, 16), 3u);
}

SAMPLE("the counter saturates") {
    TwoBitCounter c;
    CHECK(!c.predict());
    c.update(true);
    CHECK(!c.predict());
    c.update(true);
    CHECK(c.predict());
    for (int i = 0; i < 10; ++i) c.update(true);
    CHECK(c.predict());
    c.update(false);
    CHECK(c.predict());
    c.update(false);
    CHECK(!c.predict());
    for (int i = 0; i < 10; ++i) c.update(false);
    CHECK(!c.predict());
    c.update(true);
    CHECK(!c.predict());
}

TEST("a loop of 10 iterations, run 100 times") {
    Trace t;
    for (int run = 0; run < 100; ++run)
        for (int i = 0; i < 10; ++i) t.push_back({40, i != 9});
    CHECK_EQ(mispredictions(t, 64), 102u);  // 2 to warm up, then 1 per run
}

TEST("an alternating branch") {
    Trace t;
    for (int i = 0; i < 100; ++i) t.push_back({4, i % 2 == 0});
    CHECK_EQ(mispredictions(t, 64), 50u);
}

TEST("separate entries, and shared ones") {
    Trace t;
    for (int i = 0; i < 100; ++i) { t.push_back({16, true}); t.push_back({17, false}); }
    CHECK_EQ(mispredictions(t, 16), 2u);
    CHECK_EQ(mispredictions(t, 1), 100u);
}

TEST("nothing to predict, and never taken") {
    CHECK_EQ(mispredictions(Trace{}, 4), 0u);
    CHECK_EQ(mispredictions(Trace(50, Branch{3, false}), 4), 0u);
}
