#include "solution.hpp"
#include "harness.hpp"

template <FixedString S> constexpr bool kValid = requires { symbol<S>(); };

SAMPLE("pack") {
    CHECK_EQ(pack("AAPL"), 0x4141504C20202020u);
    CHECK_EQ(pack("GOOGL.US"), 0x474F4F474C2E5553u);
}

SAMPLE("symbol matches pack") {
    CHECK_EQ(symbol<"AAPL">(), 0x4141504C20202020u);
    CHECK_EQ(symbol<"MSFT">(), pack("MSFT"));
    CHECK(symbol<"AAPL">() != symbol<"MSFT">());
}

TEST("lengths") {
    CHECK(kValid<"A">);
    CHECK(kValid<"ABCDEFGH">);
    CHECK(!kValid<"ABCDEFGHI">);
    CHECK(!kValid<"">);
}

TEST("integers sort like the text") {
    const char* sorted[] = {"A", "AA", "AAPL", "AB", "B", "MSFT", "Z", "ZZZZZZZZ"};
    for (std::size_t i = 1; i < 8; ++i) CHECK(pack(sorted[i - 1]) < pack(sorted[i]));
}

TEST("works in constant expressions and at run time") {
    constexpr std::uint64_t c = symbol<"ES">();
    constexpr std::uint64_t p = pack("ES");
    CHECK_EQ(c, p);
    std::string field = "ES";
    CHECK_EQ(pack(field), c);
}
