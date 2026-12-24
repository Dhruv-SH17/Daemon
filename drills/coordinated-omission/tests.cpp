#include "solution.hpp"
#include "harness.hpp"

using V = std::vector<std::int64_t>;

SAMPLE("latency from the schedule") {
    CHECK_EQ(from_schedule({1, 35, 1, 1, 1}, 10), (V{1, 35, 26, 17, 8}));
}

SAMPLE("backfill after a stall") {
    CHECK_EQ(backfill({1, 35, 1}, 10), (V{1, 35, 25, 15, 1}));
}

TEST("no stall changes nothing") {
    CHECK_EQ(from_schedule({3, 10, 9}, 10), (V{3, 10, 9}));
    CHECK_EQ(backfill({3, 10, 19}, 10), (V{3, 10, 19}));
    CHECK_EQ(from_schedule({}, 10), V{});
    CHECK_EQ(backfill({}, 10), V{});
}

TEST("the queue drains, then the server is idle again") {
    CHECK_EQ(from_schedule({25, 1, 1, 1, 1}, 10), (V{25, 16, 7, 1, 1}));
}

TEST("a server that is always too slow falls further behind") {
    CHECK_EQ(from_schedule({12, 12, 12, 12}, 10), (V{12, 14, 16, 18}));
}

TEST("a hidden sample equal to the interval counts") {
    CHECK_EQ(backfill({20}, 10), (V{20, 10}));
    CHECK_EQ(backfill({30, 5}, 10), (V{30, 20, 10, 5}));
}

TEST("no interval means no correction") {
    CHECK_EQ(backfill({5, 100}, 0), (V{5, 100}));
    CHECK_EQ(backfill({5, 100}, -1), (V{5, 100}));
}
