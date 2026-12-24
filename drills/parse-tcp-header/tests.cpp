#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Bytes = std::vector<std::byte>;
static Bytes make(int flags, std::vector<int> options = {}, const std::string& payload = "") {
    while (options.size() % 4) options.push_back(0);
    std::vector<int> h{0x1f, 0x90, 0xc3, 0x50, 0xde, 0xad, 0xbe, 0xef, 0x01, 0x02, 0x03, 0x04,
                       static_cast<int>((20 + options.size()) / 4) << 4, flags, 0xfa, 0xf0, 0, 0, 0, 0};
    h.insert(h.end(), options.begin(), options.end());
    Bytes b;
    b.reserve(h.size() + payload.size());
    for (int x : h) b.push_back(static_cast<std::byte>(x));
    for (char c : payload) b.push_back(static_cast<std::byte>(c));
    return b;
}

SAMPLE("a SYN with options") {
    auto t = parse_tcp(make(0x02, {2, 4, 0x05, 0xb4, 1, 3, 3, 7}));
    CHECK(t.has_value());
    CHECK_EQ(t->source_port, 8080);
    CHECK_EQ(t->destination_port, 50000);
    CHECK_EQ(t->seq, 0xdeadbeefu);
    CHECK_EQ(t->ack, 0x01020304u);
    CHECK_EQ(t->window, 64240);
    CHECK(t->syn && !t->has_ack && !t->fin && !t->rst && !t->psh);
    CHECK(t->mss == 1460);
    CHECK(t->window_scale == 7);
    CHECK_EQ(t->payload.size(), 0u);
}

SAMPLE("data without options") {
    const Bytes b = make(0x18, {}, "hello");
    auto t = parse_tcp(b);
    CHECK(t.has_value());
    CHECK(t->has_ack && t->psh && !t->syn);
    CHECK(!t->mss && !t->window_scale);
    CHECK_EQ(t->payload.size(), 5u);
    CHECK(t->payload.data() == b.data() + 20);
}

TEST("each flag") {
    for (int bit = 0; bit < 8; ++bit) {
        auto t = parse_tcp(make(1 << bit));
        CHECK(t.has_value());
        CHECK_EQ(t->fin, bit == 0);
        CHECK_EQ(t->syn, bit == 1);
        CHECK_EQ(t->rst, bit == 2);
        CHECK_EQ(t->psh, bit == 3);
        CHECK_EQ(t->has_ack, bit == 4);
    }
}

TEST("unknown options are skipped, and the payload starts after them") {
    // Two bytes of padding, then a 10-byte timestamp option: the usual layout on Linux.
    const Bytes b = make(0x10, {1, 1, 8, 10, 2, 4, 9, 9, 3, 3, 9, 9}, "xyz");
    auto t = parse_tcp(b);
    CHECK(t.has_value());
    CHECK(!t->mss && !t->window_scale);
    CHECK_EQ(t->payload.size(), 3u);
    CHECK(t->payload.data() == b.data() + 32);
}

TEST("the end marker stops the list") {
    auto t = parse_tcp(make(0x02, {0, 2, 4, 1, 1, 0, 0, 0}));
    CHECK(t.has_value());
    CHECK(!t->mss);
}

TEST("the last copy of an option counts") {
    auto t = parse_tcp(make(0x02, {2, 4, 0, 1, 2, 4, 0, 2}));
    CHECK(t.has_value());
    CHECK(t->mss == 2);
}

TEST("malformed options") {
    CHECK_MSG(!parse_tcp(make(2, {8, 0, 0, 0})), "a length of 0");
    CHECK_MSG(!parse_tcp(make(2, {8, 1, 0, 0})), "a length of 1");
    CHECK_MSG(!parse_tcp(make(2, {8, 5, 0, 0})), "a length past the header");
    CHECK_MSG(!parse_tcp(make(2, {1, 1, 1, 8})), "no length byte");
    CHECK_MSG(!parse_tcp(make(2, {2, 3, 5, 0})), "an MSS option of the wrong length");
    CHECK_MSG(!parse_tcp(make(2, {3, 4, 5, 0})), "a window scale of the wrong length");
    CHECK_MSG(!parse_tcp(make(2, {1, 1, 1, 8}, "\x04zzzz")), "an option may not run into the payload");
}

TEST("bad header lengths") {
    Bytes b = make(0x10, {}, "0123456789");
    b[12] = std::byte{0x40};
    CHECK(!parse_tcp(b));
    b[12] = std::byte{0x80};
    CHECK(!parse_tcp(b));
    const Bytes full = make(0x10, {1, 1, 1, 1});
    for (std::size_t n = 0; n < full.size(); ++n)
        CHECK(!parse_tcp(Bytes(full.begin(), full.begin() + static_cast<std::ptrdiff_t>(n))));
}

TEST("random bytes never read out of bounds or hang") {
    std::mt19937 rng(19);
    for (int i = 0; i < 50000; ++i) {
        Bytes b(rng() % 70);
        for (auto& x : b) x = static_cast<std::byte>(rng() % 12);
        if (b.size() > 12) b[12] = static_cast<std::byte>(rng());
        if (auto t = parse_tcp(b)) CHECK(t->payload.size() + 20 <= b.size());
    }
}
