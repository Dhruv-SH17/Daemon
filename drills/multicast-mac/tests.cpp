#include "solution.hpp"
#include "harness.hpp"
using Mac = std::array<std::uint8_t, 6>;
static std::string text(const Mac& m) {
    char b[18];
    std::snprintf(b, sizeof b, "%02x:%02x:%02x:%02x:%02x:%02x", m[0], m[1], m[2], m[3], m[4], m[5]);
    return b;
}

SAMPLE("the example") {
    CHECK_EQ(text(multicast_mac(0xefc00102)), std::string("01:00:5e:40:01:02"));
    CHECK_EQ(text(multicast_mac(0xe0400102)), std::string("01:00:5e:40:01:02"));
    CHECK_EQ(groups_with_same_mac(0xefc00102).size(), 32u);
}

SAMPLE("the multicast range") {
    CHECK(!is_multicast(0xdfffffff));  // 223.255.255.255
    CHECK(is_multicast(0xe0000000));   // 224.0.0.0
    CHECK(is_multicast(0xefffffff));   // 239.255.255.255
    CHECK(!is_multicast(0xf0000000));  // 240.0.0.0
    CHECK(!is_multicast(0xffffffff));
    CHECK(!is_multicast(0x0a000001));
}

TEST("more addresses") {
    CHECK_EQ(text(multicast_mac(0xe0000001)), std::string("01:00:5e:00:00:01"));
    CHECK_EQ(text(multicast_mac(0xefffffff)), std::string("01:00:5e:7f:ff:ff"));
    CHECK_EQ(text(multicast_mac(0xef80abcd)), std::string("01:00:5e:00:ab:cd"));
}

TEST("the groups that share an address") {
    const std::uint32_t group = 0xe97fa55a;
    const auto all = groups_with_same_mac(group);
    CHECK_EQ(all.size(), 32u);
    CHECK_EQ(all.front(), 0xe07fa55au);
    CHECK_EQ(all.back(), 0xefffa55au);
    CHECK(std::find(all.begin(), all.end(), group) != all.end());
    for (std::size_t i = 0; i < all.size(); ++i) {
        CHECK(is_multicast(all[i]));
        CHECK_EQ(text(multicast_mac(all[i])), text(multicast_mac(group)));
        if (i) CHECK(all[i - 1] < all[i]);
    }
}
