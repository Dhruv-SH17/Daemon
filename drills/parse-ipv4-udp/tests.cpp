#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Bytes = std::vector<std::byte>;
static void put16(Bytes& b, std::size_t at, unsigned v) {
    b[at] = static_cast<std::byte>(v >> 8);
    b[at + 1] = static_cast<std::byte>(v);
}
// 10.0.0.1:5000 -> 239.1.2.3:6000
static Bytes make(std::size_t payload, std::size_t options = 0, std::size_t padding = 0) {
    const std::size_t header = 20 + options;
    Bytes b(header + 8 + payload + padding);
    b[0] = static_cast<std::byte>(0x40 | header / 4);
    put16(b, 2, static_cast<unsigned>(header + 8 + payload));
    put16(b, 6, 0x4000);  // don't fragment
    b[9] = std::byte{17};
    put16(b, 12, 0x0a00); put16(b, 14, 0x0001);
    put16(b, 16, 0xef01); put16(b, 18, 0x0203);
    for (std::size_t i = 20; i < header; ++i) b[i] = std::byte{1};
    put16(b, header, 5000); put16(b, header + 2, 6000);
    put16(b, header + 4, static_cast<unsigned>(8 + payload));
    for (std::size_t i = 0; i < payload; ++i) b[header + 8 + i] = static_cast<std::byte>('a' + i % 26);
    for (std::size_t i = 0; i < padding; ++i) b[b.size() - 1 - i] = std::byte{0xee};
    return b;
}

SAMPLE("a short packet with padding") {
    Bytes b = make(2, 0, 30);
    auto d = parse_ipv4_udp(b);
    CHECK(d.has_value());
    CHECK_EQ(d->source_ip, 0x0a000001u);
    CHECK_EQ(d->destination_ip, 0xef010203u);
    CHECK_EQ(d->source_port, 5000);
    CHECK_EQ(d->destination_port, 6000);
    CHECK_EQ(d->payload.size(), 2u);
    CHECK(d->payload.data() == b.data() + 28);
}

SAMPLE("not UDP") {
    Bytes b = make(4);
    b[9] = std::byte{6};
    CHECK(!parse_ipv4_udp(b));
}

TEST("options make the header longer") {
    for (std::size_t options = 0; options <= 40; options += 4) {
        Bytes b = make(5, options);
        auto d = parse_ipv4_udp(b);
        CHECK(d.has_value());
        CHECK_EQ(d->source_port, 5000);
        CHECK_EQ(d->payload.size(), 5u);
        CHECK(d->payload.data() == b.data() + 28 + options);
    }
}

TEST("an empty datagram is valid") {
    auto d = parse_ipv4_udp(make(0));
    CHECK(d.has_value());
    CHECK_EQ(d->payload.size(), 0u);
}

TEST("fragments are refused") {
    Bytes b = make(8);
    put16(b, 6, 0x2000);
    CHECK_MSG(!parse_ipv4_udp(b), "more fragments is set");
    put16(b, 6, 0x0001);
    CHECK_MSG(!parse_ipv4_udp(b), "the offset isn't zero");
    put16(b, 6, 0x1000);
    CHECK_MSG(!parse_ipv4_udp(b), "the offset isn't zero");
    put16(b, 6, 0x0000);
    CHECK(parse_ipv4_udp(b).has_value());
}

TEST("bad versions and lengths") {
    Bytes b = make(8);
    b[0] = std::byte{0x65};
    CHECK(!parse_ipv4_udp(b));
    b[0] = std::byte{0x44};
    CHECK_MSG(!parse_ipv4_udp(b), "a 16-byte header is too short");
    b = make(8);
    put16(b, 2, 37);
    CHECK_MSG(!parse_ipv4_udp(b), "the total length is larger than the buffer");
    put16(b, 2, 19);
    CHECK_MSG(!parse_ipv4_udp(b), "the total length is smaller than the header");
    put16(b, 2, 27);
    CHECK_MSG(!parse_ipv4_udp(b), "no room for a UDP header");
    b = make(8);
    put16(b, 24, 7);
    CHECK_MSG(!parse_ipv4_udp(b), "the UDP length is below 8");
    put16(b, 24, 17);
    CHECK_MSG(!parse_ipv4_udp(b), "the UDP length is more than the space left");
    b = make(8, 0, 20);
    put16(b, 24, 20);
    CHECK_MSG(!parse_ipv4_udp(b), "the UDP datagram may not extend into the padding");
    b = make(8);
    put16(b, 24, 12);
    auto d = parse_ipv4_udp(b);
    CHECK(d.has_value());
    CHECK_EQ(d->payload.size(), 4u);
}

TEST("cut short at every length") {
    const Bytes full = make(6, 8);
    for (std::size_t n = 0; n < full.size(); ++n) {
        Bytes b(full.begin(), full.begin() + static_cast<std::ptrdiff_t>(n));
        CHECK(!parse_ipv4_udp(b));
        if (n >= 4) {
            put16(b, 2, static_cast<unsigned>(n));  // a total length that agrees with the buffer
            CHECK(!parse_ipv4_udp(b));
        }
    }
}

TEST("random bytes never read out of bounds") {
    std::mt19937 rng(11);
    for (int i = 0; i < 20000; ++i) {
        Bytes b(rng() % 80);
        for (auto& x : b) x = static_cast<std::byte>(rng());
        if (b.size() > 9) {
            b[0] = static_cast<std::byte>(0x40 | (rng() & 0xf));
            b[2] = std::byte{0};
            b[3] = static_cast<std::byte>(rng() % 90);
            b[6] = b[7] = std::byte{0};
            b[9] = std::byte{17};
        }
        if (auto d = parse_ipv4_udp(b)) {
            CHECK(d->payload.data() >= b.data() + 28);
            CHECK(d->payload.data() + d->payload.size() <= b.data() + b.size());
        }
    }
}
