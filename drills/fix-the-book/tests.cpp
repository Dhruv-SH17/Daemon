#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Ids = std::vector<std::uint64_t>;

SAMPLE("the example") {
    MiniBook b;
    CHECK(b.add(1, Side::buy, 100, 5));
    CHECK(b.add(2, Side::buy, 100, 8));
    CHECK(b.replace(1, 100, 9));
    CHECK_EQ(b.queue(Side::buy, 100), (Ids{2, 1}));
    CHECK_EQ(b.qty_at(Side::buy, 100), 17);
}

SAMPLE("the best prices") {
    MiniBook b;
    CHECK(!b.best(Side::buy));
    b.add(1, Side::buy, 99, 5);
    b.add(2, Side::buy, 100, 5);
    b.add(3, Side::sell, 103, 5);
    b.add(4, Side::sell, 102, 5);
    CHECK(b.best(Side::buy) == 100);
    CHECK(b.best(Side::sell) == 102);
}

TEST("the level goes when its last order does") {
    MiniBook b;
    b.add(1, Side::buy, 100, 5);
    b.add(2, Side::buy, 90, 5);
    CHECK(b.reduce(1, 5));
    CHECK(b.best(Side::buy) == 90);
    CHECK(b.replace(2, 80, 5));
    CHECK(b.best(Side::buy) == 80);
    CHECK(b.reduce(2, 5));
    CHECK(!b.best(Side::buy));
}

TEST("reducing by more than is left removes the order") {
    MiniBook b;
    b.add(1, Side::sell, 50, 5);
    b.add(2, Side::sell, 50, 7);
    CHECK(b.reduce(1, 100));
    CHECK_EQ(b.queue(Side::sell, 50), (Ids{2}));
    CHECK_EQ(b.qty_at(Side::sell, 50), 7);
    CHECK(!b.reduce(1, 1));
    CHECK(b.add(1, Side::sell, 50, 1));
}

TEST("a smaller or equal quantity keeps its place") {
    MiniBook b;
    b.add(1, Side::sell, 50, 5);
    b.add(2, Side::sell, 50, 5);
    CHECK(b.replace(1, 50, 5));
    CHECK(b.replace(1, 50, 2));
    CHECK_EQ(b.queue(Side::sell, 50), (Ids{1, 2}));
    CHECK_EQ(b.qty_at(Side::sell, 50), 7);
    CHECK(b.replace(1, 51, 2));
    CHECK(b.replace(1, 50, 2));
    CHECK_EQ(b.queue(Side::sell, 50), (Ids{2, 1}));
}

TEST("calls that fail change nothing") {
    MiniBook b;
    CHECK(!b.add(1, Side::buy, 10, 0));
    CHECK(b.add(1, Side::buy, 10, 5));
    CHECK(!b.add(1, Side::sell, 20, 5));
    CHECK(!b.reduce(1, 0));
    CHECK(!b.reduce(2, 1));
    CHECK(!b.replace(1, 11, 0));
    CHECK(!b.replace(2, 11, 5));
    CHECK(b.best(Side::buy) == 10);
    CHECK(!b.best(Side::sell));
    CHECK_EQ(b.qty_at(Side::buy, 10), 5);
}
