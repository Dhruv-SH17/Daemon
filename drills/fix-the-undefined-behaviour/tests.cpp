#include "solution.hpp"
#include "harness.hpp"
#include <limits>

namespace {
constexpr std::int32_t kMin = std::numeric_limits<std::int32_t>::min();
constexpr std::int32_t kMax = std::numeric_limits<std::int32_t>::max();
}  // namespace

SAMPLE("the examples") {
    CHECK_EQ(notional(2'000'000'000, 3), 6'000'000'000);
    CHECK_EQ(distance(kMin, kMax), 4'294'967'295u);
    CHECK(exceeds(kMax, 1, kMax));
    CHECK_EQ(low_mask(64), ~std::uint64_t{0});
}

TEST("notional") {
    CHECK_EQ(notional(100, 5), 500);
    CHECK_EQ(notional(-100, 5), -500);
    CHECK_EQ(notional(kMin, kMin), std::int64_t{1} << 62);
    CHECK_EQ(notional(kMax, kMin), std::int64_t{kMax} * kMin);
}

TEST("distance") {
    CHECK_EQ(distance(3, 10), 7u);
    CHECK_EQ(distance(10, 3), 7u);
    CHECK_EQ(distance(5, 5), 0u);
    CHECK_EQ(distance(kMax, kMin), 4'294'967'295u);
    CHECK_EQ(distance(0, kMin), 2'147'483'648u);
}

TEST("exceeds") {
    CHECK(!exceeds(60, 40, 100));
    CHECK(exceeds(60, 41, 100));
    CHECK(!exceeds(kMin, kMin, kMin));
    CHECK(!exceeds(kMin, -1, kMax));
    CHECK(exceeds(kMax, kMax, kMax));
    CHECK(!exceeds(-2, 1, kMax));
    CHECK(exceeds(2, 1, kMin));
}

TEST("low_mask") {
    CHECK_EQ(low_mask(0), 0u);
    std::uint64_t want = 0;
    for (int bits = 1; bits <= 64; ++bits) {
        want = want * 2 + 1;
        CHECK_EQ(low_mask(bits), want);
    }
}

TEST("load_u32 from every alignment") {
    alignas(8) unsigned char bytes[16];
    for (int i = 0; i < 16; ++i) bytes[i] = static_cast<unsigned char>(0xF0 + i);
    for (int i = 0; i <= 12; ++i) {
        std::uint32_t want;
        std::memcpy(&want, bytes + i, 4);
        CHECK_EQ(load_u32(bytes + i), want);
    }
}
