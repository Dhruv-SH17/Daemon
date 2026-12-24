#include "solution.hpp"
#include "harness.hpp"

SAMPLE("align_up") {
    CHECK_EQ(align_up(13, 8), 16);
    CHECK_EQ(align_up(16, 8), 16);
    CHECK_EQ(align_up(0, 64), 0);
    CHECK_EQ(align_up(1, 1), 1);
    CHECK_EQ(align_up(65, 64), 128);
}

SAMPLE("carve pads, fills and then refuses") {
    alignas(16) std::byte buf[16];
    std::byte* cur = buf;
    CHECK(carve(cur, buf + 16, 1, 1) == buf);
    CHECK_EQ(cur - buf, 1);
    CHECK(carve(cur, buf + 16, 8, 8) == buf + 8);
    CHECK_EQ(cur - buf, 16);
    CHECK(carve(cur, buf + 16, 1, 1) == nullptr);
}

TEST("the address is aligned, not the offset") {
    alignas(64) std::byte buf[128];
    std::byte* cur = buf + 4;  // a buffer that starts 4 bytes past a boundary
    void* p = carve(cur, buf + 128, 8, 32);
    CHECK_EQ(static_cast<std::byte*>(p) - buf, 32);
}

TEST("no room after the padding") {
    alignas(16) std::byte buf[16];
    std::byte* cur = buf + 9;
    CHECK(carve(cur, buf + 16, 1, 16) == nullptr);
    CHECK_EQ(cur - buf, 9);
    CHECK(carve(cur, buf + 15, 1, 16) == nullptr);
    CHECK_EQ(cur - buf, 9);
}

TEST("huge sizes don't wrap round") {
    alignas(16) std::byte buf[32];
    std::byte* cur = buf + 1;
    for (std::size_t back : {0, 1, 7, 8, 9, 30}) {
        CHECK(carve(cur, buf + 32, SIZE_MAX - back, 8) == nullptr);
        CHECK_EQ(cur - buf, 1);
    }
}

TEST("exact fit") {
    alignas(16) std::byte buf[32];
    std::byte* cur = buf;
    CHECK(carve(cur, buf + 32, 32, 16) == buf);
    CHECK(cur == buf + 32);
}
