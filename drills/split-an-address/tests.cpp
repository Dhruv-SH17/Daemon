#include "solution.hpp"
#include "harness.hpp"
#include <random>

static void check_split(std::uint64_t addr, CacheShape c, std::uint64_t tag, std::uint64_t set, std::uint64_t offset) {
    const AddressParts p = split(addr, c);
    CHECK_EQ(p.tag, tag);
    CHECK_EQ(p.set, set);
    CHECK_EQ(p.offset, offset);
    CHECK_EQ(join(p, c), addr);
}

SAMPLE("48 KiB, 12 ways, 64-byte lines") {
    constexpr CacheShape l1{48 * 1024, 12, 64};
    CHECK_EQ(set_count(l1), 64u);
    check_split(0x12345, l1, 0x12, 13, 5);
}

TEST("works at compile time") {
    constexpr CacheShape l1{32 * 1024, 8, 64};
    constexpr std::size_t sets = set_count(l1);
    constexpr AddressParts p = split(4096, l1);
    constexpr std::uint64_t addr = join({1, 0, 0}, l1);
    CHECK_EQ(sets, 64u);
    CHECK_EQ(p.set, 0u);
    CHECK_EQ(p.tag, 1u);
    CHECK_EQ(addr, 4096u);
}

TEST("other shapes") {
    CHECK_EQ(set_count({1024 * 1024, 16, 64}), 1024u);
    check_split(0xABCDEF, {1024 * 1024, 16, 64}, 0xAB, 0x337, 0x2F);
    CHECK_EQ(set_count({8 * 64, 8, 64}), 1u);          // fully associative
    check_split(0x1234, {8 * 64, 8, 64}, 0x48, 0, 0x34);
    CHECK_EQ(set_count({256, 1, 16}), 16u);            // direct-mapped
    check_split(0x1234, {256, 1, 16}, 0x12, 3, 4);
}

TEST("join undoes split for random addresses") {
    std::mt19937_64 rng(1);
    const CacheShape shapes[] = {{48 * 1024, 12, 64}, {32 * 1024, 8, 64}, {1 << 20, 8, 128}, {4096, 1, 32}, {640, 10, 64}};
    for (const CacheShape c : shapes)
        for (int i = 0; i < 2000; ++i) {
            const std::uint64_t addr = rng();
            const AddressParts p = split(addr, c);
            CHECK(p.offset < c.line);
            CHECK(p.set < c.size / c.ways / c.line);
            CHECK_EQ(join(p, c), addr);
        }
}
