#include "solution.hpp"
#include "harness.hpp"

static std::uint32_t slow_crc(const std::string& s) {
    std::uint32_t c = 0xFFFFFFFFu;
    for (unsigned char b : s) {
        c ^= b;
        for (int i = 0; i < 8; ++i) c = (c >> 1) ^ ((c & 1) * 0xEDB88320u);
    }
    return ~c;
}

SAMPLE("the standard check value") { CHECK_EQ(crc32("123456789"), 0xCBF43926u); }

SAMPLE("the table") {
    CHECK_EQ(kCrcTable[0], 0u);
    CHECK_EQ(kCrcTable[1], 0x77073096u);
    CHECK_EQ(kCrcTable[255], 0x2D02EF8Du);
}

TEST("works while compiling") {
    constexpr std::uint32_t c = crc32("123456789");
    constexpr auto t = make_crc_table();
    CHECK_EQ(c, 0xCBF43926u);
    CHECK_EQ(t[1], 0x77073096u);
}

TEST("empty input") { CHECK_EQ(crc32(""), 0u); }

TEST("every byte value") {
    std::string all;
    for (int i = 0; i < 256; ++i) all += static_cast<char>(i);
    CHECK_EQ(crc32(all), slow_crc(all));
    for (int i = 0; i < 256; ++i) {
        const std::string one(1, static_cast<char>(i));
        CHECK_EQ(crc32(one), slow_crc(one));
    }
}

TEST("long messages at run time") {
    std::string s;
    std::uint32_t x = 12345;
    for (int i = 0; i < 5000; ++i) {
        x = x * 1664525u + 1013904223u;
        s += static_cast<char>(x >> 24);
    }
    CHECK_EQ(crc32(s), slow_crc(s));
}
