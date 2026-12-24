#include "solution.hpp"
#include "harness.hpp"

SAMPLE("one page, two nodes") {
    FirstTouch m(2, 100);
    CHECK(!m.home(0x1000).has_value());
    CHECK_EQ(m.access(0, 0x1000), true);
    CHECK_EQ(m.access(1, 0x1008), false);
    CHECK_EQ(m.home(0x1000).value_or(-1), 0);
    CHECK_EQ(m.remote_accesses(), 1u);
}

TEST("one thread fills the array, two nodes read it") {
    FirstTouch m(2, 1000);
    for (std::uint64_t p = 0; p < 100; ++p) CHECK(m.access(0, p * 4096));
    for (std::uint64_t p = 0; p < 100; ++p) CHECK_EQ(m.access(p < 50 ? 0 : 1, p * 4096 + 8), p < 50);
    CHECK_EQ(m.remote_accesses(), 50u);
}

TEST("each node fills its own half") {
    FirstTouch m(2, 1000);
    for (int pass = 0; pass < 3; ++pass)
        for (std::uint64_t p = 0; p < 100; ++p) CHECK(m.access(p < 50 ? 0 : 1, p * 4096));
    CHECK_EQ(m.remote_accesses(), 0u);
}

TEST("a page stays where it is") {
    FirstTouch m(2, 10);
    m.access(1, 0);
    for (int i = 0; i < 5; ++i) CHECK(!m.access(0, 100));
    CHECK(m.access(1, 200));
    CHECK_EQ(m.remote_accesses(), 5u);
}

TEST("a full node falls back to the next one") {
    FirstTouch m(3, 1);
    CHECK(m.access(1, 0x0000));
    CHECK(!m.access(1, 0x1000));  // node 1 is full, so this goes to node 2
    CHECK_EQ(m.home(0x1000).value_or(-1), 2);
    CHECK(!m.access(1, 0x2000));  // wraps round to node 0
    CHECK_EQ(m.home(0x2000).value_or(-1), 0);
    CHECK_EQ(m.remote_accesses(), 2u);
}

TEST("out of memory changes nothing") {
    FirstTouch m(2, 1);
    m.access(0, 0x0000);
    m.access(0, 0x1000);
    const std::size_t before = m.remote_accesses();
    CHECK_THROWS_AS(m.access(0, 0x2000), std::bad_alloc);
    CHECK(!m.home(0x2000).has_value());
    CHECK_EQ(m.remote_accesses(), before);
    CHECK(m.access(0, 0x0FFF));
}
