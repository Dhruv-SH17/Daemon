#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <optional>
#include <random>

static int port_of(const RouteTable& t, std::uint32_t a) { return t.lookup(a).value_or(-1); }  // -1 means no route

SAMPLE("the example") {
    RouteTable t;
    t.add(0x00000000, 0, 1);
    t.add(0x0a000000, 8, 2);
    t.add(0x0a010000, 16, 3);
    CHECK_EQ(port_of(t, 0x0a010203), 3);
    CHECK_EQ(port_of(t, 0x0a020203), 2);
    CHECK_EQ(port_of(t, 0x08080808), 1);
}

SAMPLE("no route") {
    RouteTable t;
    CHECK(!t.lookup(0));
    t.add(0x0a000000, 8, 2);
    CHECK(!t.lookup(0x0b000000));
}

TEST("the order of adding doesn't matter") {
    RouteTable t;
    t.add(0x0a010000, 16, 3);
    t.add(0x0a000000, 8, 2);
    t.add(0x0a010200, 24, 4);
    t.add(0x00000000, 0, 1);
    CHECK_EQ(port_of(t, 0x0a0102ff), 4);
    CHECK_EQ(port_of(t, 0x0a0103ff), 3);
    CHECK_EQ(port_of(t, 0x0affffff), 2);
    CHECK_EQ(port_of(t, 0xffffffff), 1);
}

TEST("one network at several lengths, then removed") {
    RouteTable t;
    t.add(0x0a000000, 8, 8);
    t.add(0x0a000000, 16, 16);
    t.add(0x0a000000, 32, 32);
    CHECK_EQ(port_of(t, 0x0a000000), 32);
    CHECK_EQ(port_of(t, 0x0a000001), 16);
    CHECK_EQ(port_of(t, 0x0a010000), 8);
    CHECK(t.remove(0x0a000000, 16));
    CHECK(!t.remove(0x0a000000, 16));
    CHECK(!t.remove(0x0a000000, 24));
    CHECK_EQ(port_of(t, 0x0a000001), 8);
    CHECK_EQ(port_of(t, 0x0a000000), 32);
}

TEST("replacing a port") {
    RouteTable t;
    t.add(0xc0a80000, 16, 5);
    t.add(0xc0a80000, 16, 6);
    CHECK_EQ(port_of(t, 0xc0a80101), 6);
    CHECK(t.remove(0xc0a80000, 16));
    CHECK(!t.lookup(0xc0a80101));
}

TEST("random adds, removes and lookups match a linear scan") {
    std::mt19937 rng(3);
    RouteTable t;
    std::map<std::pair<int, std::uint32_t>, int> model;  // ordered by prefix length
    auto mask = [](int p) { return p == 0 ? 0u : ~0u << (32 - p); };
    for (int i = 0; i < 20000; ++i) {
        const int p = static_cast<int>(rng() % 33);
        const std::uint32_t net = (rng() & 0x80180603u) & mask(p);  // few distinct bits, so routes nest
        switch (rng() % 4) {
        case 0: t.add(net, p, i); model[{p, net}] = i; break;
        case 1: CHECK_EQ(t.remove(net, p), model.erase({p, net}) > 0); break;
        default: {
            const std::uint32_t a = rng() & 0x80180603u;
            int expected = -1;
            for (const auto& [key, port] : model)
                if ((a & mask(key.first)) == key.second) expected = port;
            CHECK_EQ(port_of(t, a), expected);
        }
        }
    }
}

TEST("50,000 routes and 200,000 lookups") {
    RouteTable t;
    for (std::uint32_t i = 0; i < 50000; ++i) t.add(0x0a000000 + (i << 8), 24, static_cast<int>(i));
    long long hits = 0;
    for (std::uint32_t i = 0; i < 200000; ++i) {
        const std::uint32_t k = i * 7919 % 100000;
        if (auto p = t.lookup(0x0a000000 + (k << 8) + 9)) {
            CHECK_EQ(*p, static_cast<int>(k));
            ++hits;
        }
    }
    CHECK_EQ(hits, 100000);
}
