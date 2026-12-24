#include "solution.hpp"
#include "harness.hpp"

using Trace = std::vector<std::uint64_t>;

SAMPLE("two lines, four accesses") {
    CHECK_EQ(count_misses(Trace{0, 4, 16, 0}, 4, 16), 2u);
}

SAMPLE("two lines that share a slot") {
    CHECK_EQ(count_misses(Trace{0, 64, 0, 64}, 4, 16), 4u);
}

TEST("the first access to line 0 is a miss") {
    CHECK_EQ(count_misses(Trace{0}, 8, 64), 1u);
    CHECK_EQ(count_misses(Trace{}, 8, 64), 0u);
}

TEST("a sequential scan misses once per line") {
    Trace t;
    for (std::uint64_t a = 0; a < 4096; a += 4) t.push_back(a);
    CHECK_EQ(count_misses(t, 16, 64), 64u);
    CHECK_EQ(count_misses(t, 16, 16), 256u);
}

TEST("a second pass hits only if everything fits") {
    Trace fits, too_big;
    for (int pass = 0; pass < 2; ++pass) {
        for (std::uint64_t a = 0; a < 16 * 64; a += 64) fits.push_back(a);
        for (std::uint64_t a = 0; a < 17 * 64; a += 64) too_big.push_back(a);
    }
    CHECK_EQ(count_misses(fits, 16, 64), 16u);
    CHECK_EQ(count_misses(too_big, 16, 64), 19u);  // only slot 0 is fought over
}

TEST("one slot, and high addresses") {
    CHECK_EQ(count_misses(Trace{5, 6, 7, 8, 7}, 1, 8), 3u);
    const std::uint64_t top = 0xFFFF'FFFF'FFFF'FFC0ull;
    CHECK_EQ(count_misses(Trace{top, top + 63, 63 * 64, top}, 64, 64), 3u);
}
