#include "solution.hpp"
#include "harness.hpp"
SAMPLE("the example") {
    auto s = parse_cidr("10.1.2.0/23");
    CHECK(s.has_value());
    CHECK_EQ(s->network, 0x0a010200u);
    CHECK_EQ(s->prefix, 23);
    auto in = parse_ipv4("10.1.3.200"), out = parse_ipv4("10.1.4.0");
    CHECK(in && out);
    CHECK(contains(*s, *in));
    CHECK(!contains(*s, *out));
}

SAMPLE("addresses") {
    CHECK(parse_ipv4("10.1.2.3") == 0x0a010203u);
    CHECK(parse_ipv4("0.0.0.0") == 0u);
    CHECK(parse_ipv4("255.255.255.255") == 0xffffffffu);
    CHECK(!parse_ipv4("10.1.2"));
}

TEST("malformed addresses") {
    for (const char* bad : {"", ".", "1.2.3.", ".1.2.3", "1..2.3", "1.2.3.4.5", "256.1.1.1", "1.1.1.256", "1.2.3.4 ",
                            " 1.2.3.4", "01.2.3.4", "1.2.3.00", "-1.2.3.4", "+1.2.3.4", "1.2.3.x", "1,2,3,4",
                            "99999999999.1.1.1", "1.2.3.4294967296", "0x1.2.3.4"})
        CHECK_MSG(!parse_ipv4(bad), std::string("should be refused: '") + bad + "'");
}

TEST("malformed subnets") {
    for (const char* bad : {"", "/", "1.2.3.4", "1.2.3.4/", "/24", "1.2.3.4/33", "1.2.3.4/-1", "1.2.3.4/08", "1.2.3.4/24 ",
                            "1.2.3.4/24/1", "1.2.3/24", "1.2.3.4/ 24", "1.2.3.4/4294967304"})
        CHECK_MSG(!parse_cidr(bad), std::string("should be refused: '") + bad + "'");
}

TEST("a view that isn't null-terminated") {
    std::vector<char> v{'1', '.', '2', '.', '3', '.', '4', '/', '3', '2'};
    v.shrink_to_fit();
    auto s = parse_cidr({v.data(), v.size()});
    CHECK(s.has_value());
    CHECK_EQ(s->prefix, 32);
}

TEST("host bits are cleared") {
    auto s = parse_cidr("10.1.2.77/24");
    CHECK(s.has_value());
    CHECK_EQ(s->network, 0x0a010200u);
    CHECK(contains(*s, 0x0a0102ffu));
}

TEST("/0 and /32") {
    auto all = parse_cidr("8.8.8.8/0"), one = parse_cidr("8.8.8.8/32");
    CHECK(all && one);
    CHECK_EQ(all->network, 0u);
    CHECK(contains(*all, 0u));
    CHECK(contains(*all, 0xffffffffu));
    CHECK(contains(*one, 0x08080808u));
    CHECK(!contains(*one, 0x08080809u));
}

TEST("the edges of every prefix length") {
    for (int p = 1; p <= 32; ++p) {
        auto s = parse_cidr("172.21.90.165/" + std::to_string(p));
        CHECK(s.has_value());
        const std::uint32_t size_less_one = p == 32 ? 0 : 0xffffffffu >> p;
        const std::uint32_t first = s->network, last = first + size_less_one;
        CHECK_EQ(first & size_less_one, 0u);
        CHECK(contains(*s, first));
        CHECK(contains(*s, last));
        CHECK(contains(*s, 0xac155aa5u));
        CHECK(!contains(*s, first - 1));
        CHECK(!contains(*s, last + 1));
    }
}
