#include "solution.hpp"
#include "harness.hpp"
#include <ranges>

using Strings = std::vector<std::string>;
static Strings collect(std::generator<std::string> g) {
    Strings out;
    for (const std::string& s : g) out.push_back(s);
    return out;
}
[[gnu::noinline]] static std::generator<long> make_ladder(long best, long tick) { return ladder(best, tick); }

SAMPLE("fields of a named string") {
    std::string m = "35=D|38=100";
    CHECK_EQ(collect(fields(m)), (Strings{"35=D", "38=100"}));
}

SAMPLE("the first three prices") {
    std::vector<long> got;
    auto prices = make_ladder(100, 5);
    for (long p : std::move(prices) | std::views::take(3)) got.push_back(p);
    CHECK_EQ(got, (std::vector<long>{100, 95, 90}));
}

TEST("a message that has gone") {
    auto g = fields(std::string("8=FIX.4.4|35=D|55=A LONG SYMBOL NAME|38=100"));
    CHECK_EQ(collect(std::move(g)), (Strings{"8=FIX.4.4", "35=D", "55=A LONG SYMBOL NAME", "38=100"}));
    auto literal = fields("a long string literal, converted for the call|b");
    CHECK_EQ(collect(std::move(literal)), (Strings{"a long string literal, converted for the call", "b"}));
}

TEST("empty parts") {
    CHECK_EQ(collect(fields("a||b")), (Strings{"a", "", "b"}));
    CHECK_EQ(collect(fields("|")), (Strings{"", ""}));
    CHECK_EQ(collect(fields("")), (Strings{""}));
}

TEST("two ladders at once") {
    auto a = make_ladder(10, 1), b = make_ladder(1000, 100);
    auto i = a.begin();
    auto j = b.begin();
    for (int n = 0; n < 5; ++n, ++i, ++j) {
        CHECK_EQ(*i, 10 - n);
        CHECK_EQ(*j, 1000 - 100 * n);
    }
}
