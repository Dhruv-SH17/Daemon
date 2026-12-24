#include "solution.hpp"
#include "harness.hpp"

static void check(const Quotes& q, std::int64_t bid, std::int64_t bid_qty, std::int64_t ask, std::int64_t ask_qty) {
    CHECK_EQ(q.bid, bid);
    CHECK_EQ(q.bid_qty, bid_qty);
    CHECK_EQ(q.ask, ask);
    CHECK_EQ(q.ask_qty, ask_qty);
}
static const Params p{1.5, 0.02, 10, 100};

SAMPLE("flat, and long") {
    check(make_quotes(p, 1000.0, 0, {998, 1002}), 998, 10, 1002, 10);
    check(make_quotes(p, 1000.0, 50, {998, 1002}), 997, 10, 1001, 10);
}

SAMPLE("close to the limit") {
    check(make_quotes(p, 1000.0, 95, {998, 1002}), 996, 5, 1000, 10);
}

TEST("short") {
    check(make_quotes(p, 1000.0, -50, {998, 1002}), 999, 10, 1003, 10);
    check(make_quotes(p, 1000.0, -97, {998, 1003}), 1000, 10, 1004, 3);
}

TEST("at and beyond the limit, only the side that reduces risk is quoted") {
    CHECK_EQ(make_quotes(p, 1000.0, 100, {998, 1002}).bid_qty, 0);
    CHECK_EQ(make_quotes(p, 1000.0, 100, {998, 1002}).ask_qty, 10);
    CHECK_EQ(make_quotes(p, 1000.0, 130, {998, 1002}).bid_qty, 0);
    CHECK_EQ(make_quotes(p, 1000.0, 130, {998, 1002}).ask_qty, 10);
    CHECK_EQ(make_quotes(p, 1000.0, -130, {998, 1002}).ask_qty, 0);
    CHECK_EQ(make_quotes(p, 1000.0, -130, {998, 1002}).bid_qty, 10);
}

TEST("quotes never cross the market") {
    const Params tight{0.25, 0, 10, 100};
    check(make_quotes(tight, 1005.0, 0, {998, 1002}), 1001, 10, 1006, 10);
    check(make_quotes(tight, 995.0, 0, {998, 1002}), 994, 10, 999, 10);
}

TEST("rounding is away from the centre, for negative prices too") {
    const Params tight{0.25, 0, 5, 100};
    check(make_quotes(tight, 10.5, 0, {0, 100}), 10, 5, 11, 5);
    check(make_quotes(tight, -10.5, 0, {-100, 100}), -11, 5, -10, 5);
    check(make_quotes(tight, 0.0, 0, {-100, 100}), -1, 5, 1, 5);
    check(make_quotes(Params{1, 0, 5, 100}, 50.0, 0, {0, 100}), 49, 5, 51, 5);  // already whole
}

TEST("a small limit cuts both sides") {
    check(make_quotes(Params{1, 0, 10, 4}, 50.0, 1, {0, 100}), 49, 3, 51, 5);
}
