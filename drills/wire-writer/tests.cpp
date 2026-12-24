#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <array>
#include <memory>

static std::string hex(std::span<const std::byte> b) {
    std::string s;
    char t[4];
    for (auto x : b) {
        std::snprintf(t, sizeof t, "%02x", std::to_integer<unsigned>(x));
        s += t;
    }
    return s;
}

SAMPLE("the example") {
    std::array<std::byte, 64> buf{};
    WireWriter w(buf);
    w.begin_message();
    w.put('X');
    w.put(std::uint32_t{258});
    w.put_text("AB", 4);
    w.end_message();
    CHECK(w.ok());
    CHECK_EQ(w.size(), 11);
    CHECK_EQ(hex(std::span(buf).first(11)), std::string("0009580000010241422020"));
}

SAMPLE("a write that doesn't fit fails, and later writes do nothing") {
    std::array<std::byte, 5> buf{};
    WireWriter w(buf);
    w.put(std::uint32_t{0x01020304});
    CHECK(w.ok());
    w.put(std::uint16_t{0xffff});
    CHECK(!w.ok());
    w.put('A');  // would have fitted
    CHECK(!w.ok());
    CHECK_EQ(w.size(), 4);
    CHECK_EQ(hex(buf), std::string("0102030400"));
}

TEST("every width, signed and unsigned") {
    std::array<std::byte, 64> buf{};
    WireWriter w(buf);
    w.put(std::int8_t{-2});
    w.put(std::int16_t{-2});
    w.put(std::int32_t{INT32_MIN});
    w.put(std::int64_t{-3});
    w.put(std::uint64_t{0x0102030405060708});
    CHECK(w.ok());
    CHECK_EQ(hex(std::span(buf).first(w.size())), std::string("fefffe80000000fffffffffffffffd0102030405060708"));
}

TEST("two messages in one buffer, filling it exactly") {
    std::array<std::byte, 8> buf{};
    WireWriter w(buf);
    w.begin_message();
    w.put(std::uint16_t{0xabcd});
    w.end_message();
    w.begin_message();
    w.put(std::uint16_t{0x1234});
    w.end_message();
    CHECK(w.ok());
    CHECK_EQ(hex(buf), std::string("0002abcd00021234"));
}

TEST("text edge cases") {
    std::array<std::byte, 6> buf{};
    WireWriter w(buf);
    w.put_text("", 0);
    w.put_text("", 2);
    w.put_text("VOD", 3);
    CHECK(w.ok());
    CHECK_EQ(w.size(), 5);
    w.put_text("AB", 1);
    CHECK(!w.ok());
    CHECK_EQ(hex(buf), std::string("2020564f4400"));
}

TEST("a huge width doesn't wrap round") {
    auto buf = std::make_unique<std::byte[]>(8);
    WireWriter w({buf.get(), 8});
    w.put(std::uint16_t{1});
    volatile std::size_t huge = SIZE_MAX;  // hides the value from compile-time warnings
    w.put_text("A", huge);
    CHECK(!w.ok());
    CHECK_EQ(w.size(), 2);
}

TEST("the largest message, and one byte more") {
    std::vector<std::byte> buf(70'000);
    for (std::size_t n : {65'535u, 65'536u}) {
        WireWriter w(buf);
        const auto before = jh::alloc_count();
        w.begin_message();
        w.put_text("", n);
        w.end_message();
        CHECK_EQ(jh::alloc_count() - before, 0);
        CHECK_EQ(w.ok(), n == 65'535);
    }
    WireWriter empty(std::span<std::byte>{});
    CHECK(empty.ok());
    empty.begin_message();
    empty.end_message();
    CHECK(!empty.ok());
    CHECK_EQ(empty.size(), 0);
}
