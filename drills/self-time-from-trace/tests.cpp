#include "solution.hpp"
#include "harness.hpp"

using V = std::vector<std::int64_t>;

SAMPLE("one call inside another") {
    CHECK_EQ(self_times(2, {{0, true, 0}, {1, true, 10}, {1, false, 40}, {0, false, 50}}), (V{20, 30}));
}

TEST("nothing traced") {
    CHECK_EQ(self_times(3, {}), (V{0, 0, 0}));
    CHECK_EQ(self_times(0, {}), V{});
}

TEST("idle time between calls belongs to nobody") {
    CHECK_EQ(self_times(2, {{0, true, 100}, {0, false, 110}, {1, true, 500}, {1, false, 503}, {0, true, 600}, {0, false, 601}}), (V{11, 3}));
}

TEST("recursion") {
    CHECK_EQ(self_times(2, {{0, true, 0}, {0, true, 5}, {1, true, 6}, {0, true, 10}, {0, false, 12}, {1, false, 13}, {0, false, 20}, {0, false, 21}}), (V{16, 5}));
}

TEST("the trace stops with functions open") {
    CHECK_EQ(self_times(3, {{0, true, 0}, {1, true, 7}, {2, true, 9}}), (V{7, 2, 0}));
}

TEST("several children, and events at the same time") {
    CHECK_EQ(self_times(3, {{0, true, 1}, {1, true, 1}, {1, false, 4}, {2, true, 4}, {2, false, 4}, {1, true, 6}, {1, false, 7}, {0, false, 10}}), (V{5, 4, 0}));
}
