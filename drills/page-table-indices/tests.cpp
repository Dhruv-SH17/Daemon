#include "solution.hpp"
#include "harness.hpp"
#include <random>

static void check_parts(std::uint64_t va, unsigned a, unsigned b, unsigned c, unsigned d, unsigned offset) {
    const VaParts p = split_va(va);
    CHECK_EQ(p.pml4, a);
    CHECK_EQ(p.pdpt, b);
    CHECK_EQ(p.pd, c);
    CHECK_EQ(p.pt, d);
    CHECK_EQ(p.offset, offset);
}

SAMPLE("the examples") {
    check_parts(0x0000'7FFF'FFFF'F123, 255, 511, 511, 511, 0x123);
    check_parts(0x20'1000, 0, 0, 1, 1, 0);
    CHECK(!is_canonical(0x0000'8000'0000'0000));
}

TEST("each index alone") {
    check_parts(std::uint64_t{1} << 39, 1, 0, 0, 0, 0);
    check_parts(std::uint64_t{1} << 30, 0, 1, 0, 0, 0);
    check_parts(std::uint64_t{1} << 21, 0, 0, 1, 0, 0);
    check_parts(std::uint64_t{1} << 12, 0, 0, 0, 1, 0);
    check_parts(4095, 0, 0, 0, 0, 4095);
}

TEST("canonical addresses") {
    CHECK(is_canonical(0));
    CHECK(is_canonical(0x0000'7FFF'FFFF'FFFF));
    CHECK(is_canonical(0xFFFF'8000'0000'0000));
    CHECK(is_canonical(~std::uint64_t{0}));
    CHECK(!is_canonical(0xFFFF'7FFF'FFFF'FFFF));
    CHECK(!is_canonical(0x0001'0000'0000'0000));
}

TEST("the upper half") {
    constexpr VaParts lowest = split_va(0xFFFF'8000'0000'0000);  // these must work at compile time
    constexpr std::uint64_t joined = join_va({256, 0, 0, 0, 0});
    CHECK_EQ(lowest.pml4, 256u);
    CHECK_EQ(joined, 0xFFFF'8000'0000'0000);
    CHECK_EQ(join_va({511, 511, 511, 511, 4095}), ~std::uint64_t{0});
    CHECK_EQ(join_va({255, 0, 0, 0, 1}), 0x0000'7F80'0000'0001u);
}

TEST("join undoes split for random canonical addresses") {
    std::mt19937_64 rng(1);
    for (int i = 0; i < 10000; ++i) {
        std::uint64_t va = rng() >> 17;
        if (i % 2) va |= 0xFFFF'8000'0000'0000;
        CHECK(is_canonical(va));
        CHECK_EQ(join_va(split_va(va)), va);
    }
}
