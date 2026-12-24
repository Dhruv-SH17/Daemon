#include "solution.hpp"
#include "harness.hpp"
static std::vector<std::byte> bytes(std::initializer_list<int> v) {
    std::vector<std::byte> out;
    for (int b : v) out.push_back(static_cast<std::byte>(b));
    out.shrink_to_fit();
    return out;
}
using Mac = std::array<std::uint8_t, 6>;

SAMPLE("untagged IPv4") {
    auto f = bytes({1, 2, 3, 4, 5, 6, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0x08, 0x00, 0x45, 0x99});
    auto e = parse_ethernet(f);
    CHECK(e.has_value());
    CHECK((e->destination == Mac{1, 2, 3, 4, 5, 6}));
    CHECK((e->source == Mac{0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6}));
    CHECK(!e->vlan.has_value());
    CHECK_EQ(e->type, 0x0800);
    CHECK_EQ(e->payload.size(), 2u);
    CHECK(e->payload.data() == f.data() + 14);
}

SAMPLE("tagged, with priority bits set") {
    auto f = bytes({1, 0, 0x5e, 1, 2, 3, 0, 0x1b, 0x21, 0xaa, 0xbb, 0xcc, 0x81, 0, 0xa0, 0x64, 8, 0, 0x45});
    auto e = parse_ethernet(f);
    CHECK(e.has_value());
    CHECK(e->vlan.has_value());
    CHECK_EQ(*e->vlan, 100);
    CHECK_EQ(e->type, 0x0800);
    CHECK_EQ(e->payload.size(), 1u);
    CHECK(e->payload.data() == f.data() + 18);
}

TEST("every length of a tagged frame is safe") {
    const auto full = bytes({1, 0, 0x5e, 1, 2, 3, 0, 0x1b, 0x21, 0xaa, 0xbb, 0xcc, 0x81, 0, 0x0f, 0xff, 0x86, 0xdd, 7});
    for (std::size_t n = 0; n <= full.size(); ++n) {
        std::vector<std::byte> f(full.begin(), full.begin() + static_cast<std::ptrdiff_t>(n));
        auto e = parse_ethernet(f);
        CHECK_EQ(e.has_value(), n >= 18);
        if (e) {
            CHECK_EQ(*e->vlan, 4095);
            CHECK_EQ(e->type, 0x86dd);
            CHECK_EQ(e->payload.size(), n - 18);
        }
    }
}

TEST("every length of an untagged frame is safe") {
    const auto full = bytes({1, 0, 0x5e, 1, 2, 3, 0, 0x1b, 0x21, 0xaa, 0xbb, 0xcc, 8, 6, 9});
    for (std::size_t n = 0; n <= full.size(); ++n) {
        std::vector<std::byte> f(full.begin(), full.begin() + static_cast<std::ptrdiff_t>(n));
        auto e = parse_ethernet(f);
        CHECK_EQ(e.has_value(), n >= 14);
        if (e) CHECK_EQ(e->payload.size(), n - 14);
    }
}

TEST("only one tag is removed") {
    auto f = bytes({1, 0, 0x5e, 1, 2, 3, 0, 0x1b, 0x21, 0xaa, 0xbb, 0xcc, 0x81, 0, 0, 5, 0x81, 0, 0, 6, 8, 0});
    auto e = parse_ethernet(f);
    CHECK(e.has_value());
    CHECK_EQ(*e->vlan, 5);
    CHECK_EQ(e->type, 0x8100);
    CHECK_EQ(e->payload.size(), 4u);
}
