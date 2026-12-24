#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <random>

static std::vector<std::byte> bytes(std::initializer_list<int> v) {
    std::vector<std::byte> out;
    for (int b : v) out.push_back(static_cast<std::byte>(b));
    out.shrink_to_fit();
    return out;
}

SAMPLE("the example header") {
    auto h = bytes({0x45, 0, 0, 0x73, 0, 0, 0x40, 0, 0x40, 0x11, 0, 0, 0xc0, 0xa8, 0, 1, 0xc0, 0xa8, 0, 0xc7});
    CHECK_EQ(internet_checksum(h), 0xb861);
    h[10] = std::byte{0xb8};
    h[11] = std::byte{0x61};
    CHECK(checksum_ok(h));
}

SAMPLE("a changed byte is noticed") {
    auto h = bytes({0x45, 0, 0, 0x73, 0, 0, 0x40, 0, 0x3f, 0x11, 0xb8, 0x61, 0xc0, 0xa8, 0, 1, 0xc0, 0xa8, 0, 0xc7});
    CHECK(!checksum_ok(h));
}

TEST("empty and very short blocks") {
    CHECK_EQ(internet_checksum({}), 0xffff);
    CHECK_EQ(internet_checksum(bytes({0x12})), 0xedff);
    CHECK_EQ(internet_checksum(bytes({0x12, 0x34})), 0xedcb);
    CHECK_EQ(internet_checksum(bytes({0x12, 0x34, 0x56})), 0x97cb);
}

TEST("folding can produce a second carry") {
    // 0xffff + 0xffff + 0x0001 = 0x1ffff, which folds to 0x10000, then to 1.
    CHECK_EQ(internet_checksum(bytes({0xff, 0xff, 0xff, 0xff, 0x00, 0x01})), 0xfffe);
}

TEST("one mebibyte of 0xff doesn't overflow the sum") {
    std::vector<std::byte> v(1 << 20, std::byte{0xff});
    CHECK_EQ(internet_checksum(v), 0x0000);
    CHECK(checksum_ok(v));
}

TEST("random blocks, at odd addresses, match a slow reference") {
    std::mt19937 rng(7);
    for (int round = 0; round < 500; ++round) {
        const std::size_t n = 2 + rng() % 200;
        std::vector<std::byte> store(n + 1);
        for (auto& b : store) b = static_cast<std::byte>(rng());
        std::span<std::byte> s(store.data() + 1, n);
        s[0] = s[1] = std::byte{0};
        unsigned sum = 0;
        for (std::size_t i = 0; i < n; ++i) {
            sum += std::to_integer<unsigned>(s[i]) * (i % 2 ? 1 : 256);
            if (sum > 0xffff) sum -= 0xffff;
        }
        const unsigned expected = 0xffff - sum;
        const std::uint16_t got = internet_checksum(s);
        CHECK_EQ(got, expected);
        s[0] = static_cast<std::byte>(got >> 8);
        s[1] = static_cast<std::byte>(got);
        CHECK(checksum_ok(s));
        s[n - 1] ^= std::byte{0x10};
        CHECK(!checksum_ok(s));
    }
}
