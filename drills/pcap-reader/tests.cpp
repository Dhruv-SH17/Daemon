#include "solution.hpp"
#include "harness.hpp"
using Bytes = std::vector<std::byte>;

struct Writer {
    bool big;
    Bytes out;
    void u32(std::uint32_t v) {
        for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::byte>(v >> (big ? 24 - 8 * i : 8 * i)));
    }
    Writer(bool big_endian, std::uint32_t magic, std::uint32_t link = 1) : big(big_endian) {
        u32(magic);
        for (int v : {2, 4}) {
            out.push_back(static_cast<std::byte>(big ? 0 : v));
            out.push_back(static_cast<std::byte>(big ? v : 0));
        }
        u32(0); u32(0); u32(65535); u32(link);
    }
    Writer& record(std::uint32_t s, std::uint32_t frac, const std::string& data, std::uint32_t original) {
        u32(s); u32(frac); u32(static_cast<std::uint32_t>(data.size())); u32(original);
        for (char c : data) out.push_back(static_cast<std::byte>(c));
        return *this;
    }
    Bytes done() { out.shrink_to_fit(); return out; }
};
static std::string text(const Record& r) { return {reinterpret_cast<const char*>(r.data.data()), r.data.size()}; }

SAMPLE("two records, little-endian, microseconds") {
    const Bytes f = Writer(false, 0xa1b2c3d4).record(1'700'000'000, 123'456, "first", 5).record(1'700'000'001, 7, "second", 6).done();
    auto p = PcapReader::open(f);
    CHECK(p.has_value());
    CHECK_EQ(p->link_type(), 1u);
    auto a = p->next();
    CHECK(a.has_value());
    CHECK_EQ(a->time_ns, 1'700'000'000'123'456'000ull);
    CHECK_EQ(a->original_length, 5u);
    CHECK_EQ(text(*a), std::string("first"));
    auto b = p->next();
    CHECK(b.has_value());
    CHECK_EQ(b->time_ns, 1'700'000'001'000'007'000ull);
    CHECK_EQ(text(*b), std::string("second"));
    CHECK(!p->next());
    CHECK(!p->truncated());
}

SAMPLE("not a capture") {
    CHECK(!PcapReader::open({}));
    CHECK(!PcapReader::open(Bytes(24)));
    CHECK(!PcapReader::open(Writer(false, 0x0a0d0d0a).done()));
}

TEST("all four kinds of file") {
    for (bool big : {false, true})
        for (bool nano : {false, true}) {
            const Bytes f = Writer(big, nano ? 0xa1b23c4d : 0xa1b2c3d4, 101).record(4'000'000'000, 999'999, "x", 300).done();
            auto p = PcapReader::open(f);
            CHECK(p.has_value());
            CHECK_EQ(p->link_type(), 101u);
            auto r = p->next();
            CHECK(r.has_value());
            CHECK_EQ(r->time_ns, 4'000'000'000'000'000'000ull + (nano ? 999'999ull : 999'999'000ull));
            CHECK_EQ(r->original_length, 300u);
        }
}

TEST("packets cut short by the capture limit") {
    const Bytes f = Writer(false, 0xa1b23c4d).record(1, 0, "abcd", 1500).record(2, 0, "", 60).record(3, 0, "ef", 2).done();
    auto p = PcapReader::open(f);
    CHECK(p.has_value());
    auto a = p->next(), b = p->next(), c = p->next();
    CHECK(a && b && c);
    CHECK_EQ(text(*a), std::string("abcd"));
    CHECK_EQ(a->original_length, 1500u);
    CHECK_EQ(b->data.size(), 0u);
    CHECK_EQ(b->original_length, 60u);
    CHECK_EQ(text(*c), std::string("ef"));
    CHECK(!p->next());
    CHECK(!p->truncated());
}

TEST("an empty capture") {
    const Bytes f = Writer(true, 0xa1b2c3d4).done();
    auto p = PcapReader::open(f);
    CHECK(p.has_value());
    CHECK(!p->next());
    CHECK(!p->truncated());
}

TEST("cut off at every length") {
    const Bytes full = Writer(false, 0xa1b2c3d4).record(1, 0, "abc", 3).record(2, 0, "defg", 4).done();
    for (std::size_t n = 0; n <= full.size(); ++n) {
        const Bytes f(full.begin(), full.begin() + static_cast<std::ptrdiff_t>(n));
        auto p = PcapReader::open(f);
        CHECK_EQ(p.has_value(), n >= 24);
        if (!p) continue;
        CHECK(!p->truncated());
        int count = 0;
        while (p->next()) ++count;
        CHECK_EQ(count, n >= 63 ? 2 : n >= 43 ? 1 : 0);
        CHECK_EQ(p->truncated(), n != 24 && n != 43 && n != 63);
        CHECK(!p->next());
        CHECK_EQ(p->truncated(), n != 24 && n != 43 && n != 63);
    }
}

TEST("a huge captured length") {
    Writer w(false, 0xa1b2c3d4);
    w.u32(1); w.u32(0); w.u32(0xffffffff); w.u32(0xffffffff);
    const Bytes f = w.record(2, 0, "abc", 3).done();
    auto p = PcapReader::open(f);
    CHECK(p.has_value());
    CHECK(!p->next());
    CHECK(p->truncated());
}
