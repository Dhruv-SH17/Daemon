#include "solution.hpp"
#include "harness.hpp"
#include <array>
#include <map>

enum class Side : char { Buy = '1', Sell = '2' };
enum Level { kLow = 3, kHigh = 40 };
struct Plain { int x; };

template <class T> constexpr bool kCallable = requires(const T& x) { encode(x); };

SAMPLE("single values") {
    CHECK_EQ(encode(Side::Buy), std::string("1"));
    CHECK_EQ(encode(true), std::string("Y"));
    CHECK_EQ(encode(false), std::string("N"));
    CHECK_EQ(encode('x'), std::string("x"));
    CHECK_EQ(encode(-42), std::string("-42"));
    CHECK_EQ(encode("AAPL"), std::string("AAPL"));
}

SAMPLE("lists") {
    CHECK_EQ(encode(std::vector{10, 20, 30}), std::string("10,20,30"));
    CHECK_EQ(encode(std::vector<int>{}), std::string(""));
}

SAMPLE("unsupported types") {
    CHECK(Encodable<int>);
    CHECK(!Encodable<double>);
    CHECK(!Encodable<Plain>);
}

TEST("text is not a list of letters") {
    CHECK_EQ(encode(std::string("ES")), std::string("ES"));
    CHECK_EQ(encode(std::string_view("NQ")), std::string("NQ"));
    CHECK_EQ(encode(std::vector<std::string>{"ES", "NQ"}), std::string("ES,NQ"));
}

TEST("other integers and enums") {
    CHECK_EQ(encode(18'000'000'000'000'000'000u), std::string("18000000000000000000"));
    CHECK_EQ(encode(static_cast<unsigned char>(65)), std::string("65"));
    CHECK_EQ(encode(kHigh), std::string("40"));
    CHECK_EQ(encode(std::array{Side::Buy, Side::Sell}), std::string("1,2"));
    CHECK_EQ(encode(std::vector<char>{'a', 'b'}), std::string("a,b"));
}

TEST("the call and the concept agree") {
    CHECK(kCallable<int> && Encodable<int>);
    CHECK(kCallable<std::vector<int>> && Encodable<std::vector<int>>);
    CHECK(!kCallable<double> && !Encodable<double>);
    CHECK(!kCallable<Plain> && !Encodable<Plain>);
    CHECK((!kCallable<void*> && !Encodable<void*>));
    CHECK((!kCallable<std::vector<double>> && !Encodable<std::vector<double>>));
    CHECK((!kCallable<std::vector<bool>> && !Encodable<std::vector<bool>>));
    CHECK((!kCallable<std::vector<std::vector<int>>> && !Encodable<std::vector<std::vector<int>>>));
    CHECK((!kCallable<std::map<int, int>> && !Encodable<std::map<int, int>>));
}
