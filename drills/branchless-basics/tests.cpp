#include "solution.hpp"
#include "harness.hpp"
#include <limits>

SAMPLE("the examples") {
    CHECK_EQ(pick(true, 5, 9), 5);
    CHECK_EQ(pick(false, 5, 9), 9);
    CHECK_EQ(smaller(-3, 4), -3);
    CHECK_EQ(larger(-3, 4), 4);
    CHECK_EQ(magnitude(-7), 7u);
    CHECK_EQ(sign(-7), -1);
}

TEST("every pair of interesting values") {
    constexpr std::int32_t lo = std::numeric_limits<std::int32_t>::min(), hi = std::numeric_limits<std::int32_t>::max();
    const std::int32_t values[] = {lo, lo + 1, -1000, -2, -1, 0, 1, 2, 1000, hi - 1, hi};
    for (const std::int32_t a : values) {
        for (const std::int32_t b : values) {
            CHECK_EQ(pick(true, a, b), a);
            CHECK_EQ(pick(false, a, b), b);
            CHECK_EQ(smaller(a, b), a < b ? a : b);
            CHECK_EQ(larger(a, b), a < b ? b : a);
        }
        const std::int64_t wide = a;
        CHECK_EQ(magnitude(a), static_cast<std::uint32_t>(wide < 0 ? -wide : wide));
        CHECK_EQ(sign(a), a > 0 ? 1 : a < 0 ? -1 : 0);
    }
}

TEST("works at compile time") {
    constexpr std::int32_t a = smaller(2, 1), b = larger(2, 1);
    constexpr std::uint32_t c = magnitude(-5);
    constexpr int d = sign(9);
    CHECK_EQ(a, 1);
    CHECK_EQ(b, 2);
    CHECK_EQ(c, 5u);
    CHECK_EQ(d, 1);
}
