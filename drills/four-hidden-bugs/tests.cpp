#include "solution.hpp"
#include "harness.hpp"

SAMPLE("last_index_of") {
    CHECK_EQ(last_index_of({5, 6, 5}, 5), 2);
    CHECK_EQ(last_index_of({5, 6, 5}, 6), 1);
    CHECK_EQ(last_index_of({5, 6, 5}, 9), -1);
}

SAMPLE("longest_name") {
    const std::vector<std::string> names{"bid", "offer"};
    CHECK_EQ(longest_name(names), std::string_view("offer"));
}

SAMPLE("checksum") { CHECK_EQ(checksum("ab"), 9832); }

SAMPLE("rotate_left") { CHECK_EQ(rotate_left(0x80000001u, 1), 3); }

TEST("last_index_of on an empty vector, and at the front") {
    CHECK_EQ(last_index_of({}, 1), -1);
    CHECK_EQ(last_index_of({1, 2, 3}, 1), 0);
}

TEST("longest_name returns a view into the vector") {
    const std::vector<std::string> names{"a", std::string(60, 'b'), std::string(60, 'c'), "d"};
    const std::string_view got = longest_name(names);
    CHECK_EQ(got, std::string_view(names[1]));
    CHECK(got.data() == names[1].data());
    CHECK(longest_name({}).empty());
}

TEST("checksum of long text wraps") {
    std::uint64_t want = 7;
    const std::string text(100, '\xF0');
    for (unsigned char c : text) want = (want * 31 + c) & 0xFFFFFFFFu;
    CHECK_EQ(checksum(text), want);
    CHECK_EQ(checksum(""), 7);
}

TEST("rotate_left by every amount") {
    const std::uint32_t x = 0x12345678u;
    for (unsigned n = 0; n < 32; ++n) {
        std::uint32_t want = 0;
        for (unsigned b = 0; b < 32; ++b)
            if (x >> b & 1) want |= 1u << ((b + n) % 32);
        CHECK_EQ(rotate_left(x, n), want);
    }
}
