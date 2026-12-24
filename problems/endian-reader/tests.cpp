#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <memory>
#include <random>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

// Exact-size heap storage, so that AddressSanitizer sees any read past the end.
class Bytes {
public:
    Bytes(std::initializer_list<int> values, std::size_t offset = 0)
        : mem_(new std::byte[offset + values.size()]), span_(mem_.get() + offset, values.size()) {
        std::size_t i = offset;
        for (int v : values) mem_[i++] = static_cast<std::byte>(v);
    }
    std::span<const std::byte> span() const { return span_; }

private:
    std::unique_ptr<std::byte[]> mem_;
    std::span<const std::byte> span_;
};

SAMPLE("reads an integer, then text") {
    Bytes b({0x00, 0x00, 0x01, 0x02, 0x41, 0x42, 0x20, 0x20});
    ByteReader r(b.span());
    CHECK_EQ(r.remaining(), 8);
    std::uint32_t x = 0;
    CHECK(r.read(x));
    CHECK_EQ(x, 258);
    std::string_view s;
    CHECK(r.read_text(4, s));
    CHECK_EQ(s, "AB");
    CHECK_EQ(r.remaining(), 0);
    CHECK(!r.skip(1));
}

SAMPLE("decodes an Add Order message") {
    Bytes b({'A',                                             // message type
             0x00, 0x2A,                                      // stock locate
             0x00, 0x00,                                      // tracking number
             0x1F, 0x1A, 0xCE, 0xD8, 0x9A, 0x01,              // timestamp, ns since midnight
             0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xE2, 0x40,  // order reference
             'B',                                             // side
             0x00, 0x00, 0x01, 0xF4,                          // shares
             'A', 'A', 'P', 'L', ' ', ' ', ' ', ' ',          // stock
             0x00, 0x1C, 0xB8, 0x64});                        // price, 4 decimals
    ByteReader r(b.span());
    CHECK_EQ(r.remaining(), 36);
    char type = 0, side = 0;
    std::uint16_t locate = 0;
    std::uint64_t timestamp = 0, reference = 0;
    std::uint32_t shares = 0, price = 0;
    std::string_view stock;
    CHECK(r.read(type) && r.read(locate) && r.skip(2) && r.read_u48(timestamp) && r.read(reference) &&
          r.read(side) && r.read(shares) && r.read_text(8, stock) && r.read(price));
    CHECK_EQ(type, 'A');
    CHECK_EQ(locate, 42);
    CHECK_EQ(timestamp, 0x1F1ACED89A01ULL);
    CHECK_EQ(reference, 123'456);
    CHECK_EQ(side, 'B');
    CHECK_EQ(shares, 500);
    CHECK_EQ(stock, "AAPL");
    CHECK_EQ(price, 1'882'212);
    CHECK_EQ(r.remaining(), 0);
}

SAMPLE("a read that doesn't fit changes nothing") {
    Bytes b({1, 2, 3});
    ByteReader r(b.span());
    std::uint32_t x = 77;
    CHECK(!r.read(x));
    CHECK_EQ(x, 77);
    CHECK_EQ(r.remaining(), 3);
    std::uint16_t y = 0;
    CHECK(r.read(y));
    CHECK_EQ(y, 0x0102);
}

TEST("every width, with the top bit set") {
    Bytes b({0xFE, 0xFD, 0xFC, 0xFB, 0xFA, 0xF9, 0xF8, 0xF7});
    std::uint8_t u8 = 0;
    std::uint16_t u16 = 0;
    std::uint32_t u32 = 0;
    std::uint64_t u48 = 0, u64 = 0;
    CHECK(ByteReader(b.span()).read(u8));
    CHECK(ByteReader(b.span()).read(u16));
    CHECK(ByteReader(b.span()).read(u32));
    CHECK(ByteReader(b.span()).read_u48(u48));
    CHECK(ByteReader(b.span()).read(u64));
    CHECK_EQ(u8, 0xFE);
    CHECK_EQ(u16, 0xFEFD);
    CHECK_EQ(u32, 0xFEFDFCFBu);
    CHECK_EQ(u48, 0xFEFDFCFBFAF9ull);
    CHECK_EQ(u64, 0xFEFDFCFBFAF9F8F7ull);
}

TEST("signed values") {
    Bytes b({0xFF, 0xFF, 0xFE, 0x80, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x9C});
    ByteReader r(b.span());
    std::int8_t i8 = 0;
    std::int16_t i16 = 0;
    std::int32_t i32 = 0;
    std::int64_t i64 = 0;
    CHECK(r.read(i8) && r.read(i16) && r.read(i32) && r.read(i64));
    CHECK_EQ(i8, -1);
    CHECK_EQ(i16, -2);
    CHECK_EQ(i32, std::numeric_limits<std::int32_t>::min());
    CHECK_EQ(i64, -100);
}

TEST("fields at every alignment") {
    for (std::size_t offset = 0; offset < 8; ++offset) {
        Bytes b({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}, offset);
        ByteReader r(b.span());
        std::uint64_t x = 0;
        std::uint32_t y = 0;
        std::uint16_t z = 0;
        CHECK(r.read(x) && r.read(y) && r.read(z));
        CHECK_EQ(x, 0x0102030405060708ull);
        CHECK_EQ(y, 0x090A0B0Cu);
        CHECK_EQ(z, 0x0D0E);
    }
}

TEST("every operation fails cleanly when it doesn't fit") {
    Bytes b({1, 2, 3, 4, 5});
    ByteReader r(b.span());
    std::uint64_t x = 77;
    std::string_view s = "old";
    CHECK(!r.read(x));
    CHECK(!r.read_u48(x));
    CHECK(!r.read_text(6, s));
    CHECK(!r.skip(6));
    CHECK_EQ(x, 77);
    CHECK_EQ(s, "old");
    CHECK_EQ(r.remaining(), 5);
    CHECK(r.skip(5));
    std::uint8_t y = 9;
    CHECK(!r.read(y));
    CHECK_EQ(y, 9);
}

TEST("huge lengths don't overflow the bounds check") {
    Bytes b({1, 2, 3, 4});
    ByteReader r(b.span());
    CHECK(r.skip(2));
    constexpr auto max = std::numeric_limits<std::size_t>::max();
    std::string_view s = "old";
    for (std::size_t n : {max, max - 1, max / 2 + 1}) {
        CHECK(!r.skip(n));
        CHECK(!r.read_text(n, s));
        CHECK_EQ(r.remaining(), 2);
    }
    CHECK_EQ(s, "old");
}

TEST("text keeps inner and leading spaces") {
    Bytes b({' ', 'B', ' ', 'A', ' ', ' ', ' ', ' ', 'X', 'Y'});
    ByteReader r(b.span());
    std::string_view s;
    CHECK(r.read_text(6, s));
    CHECK_EQ(s, " B A");
    CHECK_MSG(static_cast<const void*>(s.data()) == b.span().data(), "the view should point into the original data");
    s = "old";
    CHECK(r.read_text(2, s));
    CHECK_EQ(s, "");
    CHECK(r.read_text(2, s));
    CHECK_EQ(s, "XY");
}

TEST("empty data and zero lengths") {
    ByteReader r({});
    CHECK_EQ(r.remaining(), 0);
    CHECK(r.skip(0));
    std::string_view s = "old";
    CHECK(r.read_text(0, s));
    CHECK_EQ(s, "");
    char c = 'z';
    CHECK(!r.read(c));
    CHECK_EQ(c, 'z');
}

TEST("random messages decode to what was encoded, without allocating") {
    std::mt19937_64 rng(5);
    for (int round = 0; round < 500; ++round) {
        std::vector<std::byte> buf;
        std::vector<std::pair<int, std::uint64_t>> fields;
        constexpr int widths[] = {1, 2, 4, 6, 8};
        for (int i = 0; i < 20; ++i) {
            const int w = widths[rng() % 5];
            const std::uint64_t v = rng() >> (64 - 8 * w);
            for (int k = w - 1; k >= 0; --k) buf.push_back(static_cast<std::byte>((v >> (8 * k)) & 0xFF));
            fields.emplace_back(w, v);
        }
        const auto before = jh::alloc_count();
        ByteReader r(buf);
        for (auto [w, want] : fields) {
            std::uint64_t got = 0;
            std::uint8_t u8 = 0;
            std::uint16_t u16 = 0;
            std::uint32_t u32 = 0;
            switch (w) {
                case 1: CHECK(r.read(u8)); got = u8; break;
                case 2: CHECK(r.read(u16)); got = u16; break;
                case 4: CHECK(r.read(u32)); got = u32; break;
                case 6: CHECK(r.read_u48(got)); break;
                default: CHECK(r.read(got)); break;
            }
            CHECK_EQ(got, want);
        }
        CHECK_EQ(jh::alloc_count() - before, 0);
        CHECK_EQ(r.remaining(), 0);
    }
}
