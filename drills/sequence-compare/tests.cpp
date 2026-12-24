#include "solution.hpp"
#include "harness.hpp"
#include <random>

SAMPLE("the examples") {
    CHECK(seq_before(0xfffffff0u, 0x00000010u));
    CHECK(!seq_before(0x00000010u, 0xfffffff0u));
    CHECK(in_window(0x00000005u, 0xfffffff0u, 100));
    CHECK_EQ(unwrap(0x00000010u, 0x1fffffff0ull), 0x200000010ull);
    CHECK_EQ(unwrap(0xfffffff0u, 0x200000010ull), 0x1fffffff0ull);
}

SAMPLE("without a wrap") {
    CHECK(seq_before(100, 101));
    CHECK(!seq_before(101, 100));
    CHECK(!seq_before(100, 100));
    CHECK(in_window(100, 100, 1));
    CHECK(!in_window(101, 100, 1));
    CHECK(!in_window(99, 100, 50));
    CHECK_EQ(unwrap(150, 100), 150u);
    CHECK_EQ(unwrap(50, 100), 50u);
}

TEST("the furthest distances") {
    for (std::uint32_t b : {0u, 1u, 0x7fffffffu, 0x80000000u, 0xffffffffu}) {
        CHECK(seq_before(b - 0x7fffffffu, b));
        CHECK(!seq_before(b + 0x7fffffffu, b));
        CHECK(!seq_before(b, b));
    }
}

TEST("window edges") {
    CHECK(!in_window(5, 5, 0));
    CHECK(in_window(0xffffffffu, 0xfffffffeu, 4));
    CHECK(in_window(1, 0xfffffffeu, 4));
    CHECK(!in_window(2, 0xfffffffeu, 4));
    CHECK(!in_window(0xfffffffdu, 0xfffffffeu, 4));
    CHECK(in_window(9, 10, 0xffffffffu) == false);
    CHECK(in_window(8, 10, 0xffffffffu));
    CHECK(in_window(0xf0000000u, 0, 0xffffffffu));
}

TEST("a counter widened across many wraps") {
    std::uint64_t truth = 1000, seen = 1000;
    for (int i = 0; i < 100000; ++i) {
        truth += 0x1234567;
        seen = unwrap(static_cast<std::uint32_t>(truth), seen);
        CHECK_EQ(seen, truth);
    }
    CHECK(truth >> 32 > 100);
}

TEST("random numbers on both sides of the reference") {
    std::mt19937_64 rng(5);
    for (int i = 0; i < 100000; ++i) {
        const std::uint64_t ref = (rng() >> 8) + (1ull << 32);
        const std::uint64_t near = ref + (rng() % 0xffffffffull) - 0x7fffffffull;
        CHECK_EQ(unwrap(static_cast<std::uint32_t>(near), ref), near);
        CHECK_EQ(seq_before(static_cast<std::uint32_t>(near), static_cast<std::uint32_t>(ref)), near < ref);
    }
}
