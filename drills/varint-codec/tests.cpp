#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <random>

using Bytes = std::vector<std::byte>;
static Bytes bytes(std::initializer_list<int> v) {
    Bytes b;
    for (int x : v) b.push_back(static_cast<std::byte>(x));
    return b;
}
// Decodes from a heap block of exactly the right size, so that reading past it is caught.
static std::size_t decode(const Bytes& b, std::uint64_t& v) {
    auto p = std::make_unique<std::byte[]>(b.size());
    std::copy(b.begin(), b.end(), p.get());
    return get_varint({p.get(), b.size()}, v);
}

SAMPLE("300 takes two bytes") {
    Bytes out(4);
    CHECK_EQ(put_varint(out, 300), 2);
    CHECK_EQ(std::to_integer<int>(out[0]), 0xAC);
    CHECK_EQ(std::to_integer<int>(out[1]), 0x02);
    std::uint64_t v = 0;
    CHECK_EQ(decode(out, v), 2);
    CHECK_EQ(v, 300);
}

SAMPLE("zigzag") {
    const std::int64_t in[] = {0, -1, 1, -2, 2, -3};
    for (std::uint64_t i = 0; i < 6; ++i) {
        CHECK_EQ(zigzag(in[i]), i);
        CHECK_EQ(unzigzag(i), in[i]);
    }
}

TEST("lengths at the boundaries") {
    Bytes out(10);
    CHECK_EQ(put_varint(out, 0), 1);
    CHECK_EQ(put_varint(out, 127), 1);
    CHECK_EQ(put_varint(out, 128), 2);
    CHECK_EQ(put_varint(out, (1ull << 14) - 1), 2);
    CHECK_EQ(put_varint(out, 1ull << 14), 3);
    CHECK_EQ(put_varint(out, (1ull << 63) - 1), 9);
    CHECK_EQ(put_varint(out, 1ull << 63), 10);
    CHECK_EQ(put_varint(out, UINT64_MAX), 10);
}

TEST("an encoding that doesn't fit writes nothing") {
    Bytes out(2, std::byte{0x55});
    CHECK_EQ(put_varint(out, 1u << 14), 0);
    CHECK(out == Bytes(2, std::byte{0x55}));
    CHECK_EQ(put_varint(std::span<std::byte>{}, 0), 0);
}

TEST("input that is cut short") {
    std::uint64_t v = 77;
    CHECK_EQ(decode({}, v), 0);
    CHECK_EQ(decode(bytes({0x80}), v), 0);
    CHECK_EQ(decode(bytes({0xff, 0xff, 0xff}), v), 0);
    CHECK_EQ(v, 77);
}

TEST("values too large, and encodings that are longer than needed") {
    std::uint64_t v = 77;
    CHECK_EQ(decode(bytes({0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02}), v), 0);
    CHECK_EQ(decode(bytes({0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x01}), v), 0);
    CHECK_EQ(decode(bytes({0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x81}), v), 0);
    CHECK_EQ(v, 77);
    CHECK_EQ(decode(bytes({0x80, 0x00}), v), 2);
    CHECK_EQ(v, 0);
    CHECK_EQ(decode(bytes({0x81, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00}), v), 10);
    CHECK_EQ(v, 1);
}

TEST("zigzag at the extremes") {
    CHECK_EQ(zigzag(INT64_MAX), UINT64_MAX - 1);
    CHECK_EQ(zigzag(INT64_MIN), UINT64_MAX);
    CHECK_EQ(unzigzag(UINT64_MAX), INT64_MIN);
    CHECK_EQ(unzigzag(UINT64_MAX - 1), INT64_MAX);
}

TEST("random values survive a round trip") {
    std::mt19937_64 rng(2);
    Bytes out(10);
    for (int i = 0; i < 50'000; ++i) {
        const std::uint64_t x = rng() >> (rng() % 64);
        const std::size_t n = put_varint(out, x);
        std::uint64_t v = 0;
        CHECK_EQ(decode(Bytes(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(n)), v), n);
        CHECK_EQ(v, x);
        const auto s = static_cast<std::int64_t>(x);
        CHECK_EQ(unzigzag(zigzag(s)), s);
    }
}
