#include "solution.hpp"
#include "harness.hpp"

SAMPLE("the examples") {
    CHECK_EQ(lines_touched(0, 64), 1u);
    CHECK_EQ(lines_touched(60, 8), 2u);
    CHECK_EQ(straddlers(0, 24, 8), 2u);
    CHECK_EQ(straddlers(0, 32, 8), 0u);
}

TEST("edges of a line") {
    CHECK_EQ(lines_touched(63, 1), 1u);
    CHECK_EQ(lines_touched(63, 2), 2u);
    CHECK_EQ(lines_touched(56, 8), 1u);
    CHECK_EQ(lines_touched(1, 64), 2u);
    CHECK_EQ(lines_touched(63, 66), 3u);
    CHECK_EQ(lines_touched(100, 0), 0u);
    CHECK_EQ(lines_touched(0, 0), 0u);
    CHECK_EQ(lines_touched(0xFFFF'FFFF'FFFF'FFC0, 63), 1u);
}

TEST("matches counting byte by byte") {
    for (std::uint64_t addr = 0; addr < 130; ++addr)
        for (std::size_t size = 1; size < 200; ++size) {
            std::size_t want = 1;
            for (std::uint64_t b = addr + 1; b < addr + size; ++b) want += b % 64 == 0;
            CHECK_EQ(lines_touched(addr, size), want);
        }
}

TEST("arrays") {
    CHECK_EQ(straddlers(0, 24, 800), 200u);
    CHECK_EQ(straddlers(16, 32, 100), 50u);  // 16 to 47 is fine, 48 to 79 isn't
    CHECK_EQ(straddlers(0, 64, 10), 0u);
    CHECK_EQ(straddlers(8, 64, 10), 10u);
    CHECK_EQ(straddlers(0, 65, 3), 3u);
    CHECK_EQ(straddlers(0, 8, 0), 0u);
}

TEST("works at compile time") {
    constexpr std::size_t a = lines_touched(60, 8), b = straddlers(8, 64, 3);
    CHECK_EQ(a, 2u);
    CHECK_EQ(b, 3u);
}
