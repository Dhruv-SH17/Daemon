#include "solution.hpp"
#include "harness.hpp"
#include <array>
#include <random>

using Key = std::array<std::uint8_t, 40>;
static const Key default_key{0x6d, 0x5a, 0x56, 0xda, 0x25, 0x5b, 0x0e, 0xc2, 0x41, 0x67, 0x25, 0x3d, 0x43, 0xa3,
                             0x8f, 0xb0, 0xd0, 0xca, 0x2b, 0xcb, 0xae, 0x7b, 0x30, 0xb4, 0x77, 0xcb, 0x2d, 0xa3,
                             0x80, 0x30, 0xf2, 0x0c, 0x6a, 0x42, 0xb7, 0x3b, 0xbe, 0xac, 0x01, 0xfa};
static constexpr std::uint32_t ip(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return a << 24 | b << 16 | c << 8 | d;
}

SAMPLE("published test values") {
    CHECK_EQ(rss_hash(default_key, ip(66, 9, 149, 187), ip(161, 142, 100, 80), 2794, 1766), 0x51ccc178u);
    CHECK_EQ(rss_hash(default_key, ip(199, 92, 111, 2), ip(65, 69, 140, 83), 14230, 4739), 0xc626b0eau);
    CHECK_EQ(rss_hash(default_key, ip(24, 19, 198, 95), ip(12, 22, 207, 184), 12898, 38024), 0x5c2b394au);
}

SAMPLE("the indirection table") {
    const std::vector<std::uint16_t> table{3, 1, 0, 2, 5, 5, 6, 7};
    CHECK_EQ(rss_queue(0xffffff00, table), 3);
    CHECK_EQ(rss_queue(0x00000003, table), 2);
    CHECK_EQ(rss_queue(0x1234567f, table), 7);
    CHECK_EQ(rss_queue(0xdeadbeef, std::vector<std::uint16_t>{9}), 9);
}

TEST("single input bits pick out the key") {
    CHECK_EQ(rss_hash(default_key, 0, 0, 0, 0), 0u);
    CHECK_EQ(rss_hash(default_key, 0x80000000, 0, 0, 0), 0x6d5a56dau);
    CHECK_EQ(rss_hash(default_key, 0x00800000, 0, 0, 0), 0x5a56da25u);
    CHECK_EQ(rss_hash(default_key, 0, 0x80000000, 0, 0), 0x255b0ec2u);
    CHECK_EQ(rss_hash(default_key, 0, 0, 0x8000, 0), 0x4167253du);
    CHECK_EQ(rss_hash(default_key, 0, 0, 0, 0x8000), 0x253d43a3u);
    CHECK_EQ(rss_hash(Key{}, ip(10, 0, 0, 1), ip(10, 0, 0, 2), 1, 2), 0u);
}

TEST("a key that repeats every 16 bits gives both directions the same hash") {
    Key symmetric;
    for (std::size_t i = 0; i < symmetric.size(); ++i) symmetric[i] = i % 2 ? 0x5a : 0x6d;
    std::mt19937 rng(2);
    for (int i = 0; i < 1000; ++i) {
        const auto a = static_cast<std::uint32_t>(rng()), b = static_cast<std::uint32_t>(rng());
        const auto p = static_cast<std::uint16_t>(rng()), q = static_cast<std::uint16_t>(rng());
        CHECK_EQ(rss_hash(symmetric, a, b, p, q), rss_hash(symmetric, b, a, q, p));
    }
}

TEST("the hash is linear, so XOR of inputs gives XOR of hashes") {
    std::mt19937 rng(6);
    for (int i = 0; i < 1000; ++i) {
        const auto a = static_cast<std::uint32_t>(rng()), b = static_cast<std::uint32_t>(rng());
        const auto p = static_cast<std::uint16_t>(rng()), q = static_cast<std::uint16_t>(rng());
        CHECK_EQ(rss_hash(default_key, a, b, p, q),
                 rss_hash(default_key, a, 0, 0, 0) ^ rss_hash(default_key, 0, b, 0, 0) ^
                     rss_hash(default_key, 0, 0, p, 0) ^ rss_hash(default_key, 0, 0, 0, q));
    }
}
