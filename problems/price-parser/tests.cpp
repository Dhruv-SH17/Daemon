#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <random>
#include <string>
#include <string_view>

static const char* name_of(ParseStatus s) {
    switch (s) {
        case ParseStatus::Ok: return "Ok";
        case ParseStatus::Invalid: return "Invalid";
        case ParseStatus::TooPrecise: return "TooPrecise";
        case ParseStatus::Overflow: return "Overflow";
    }
    return "an unknown status";
}

static void expect(std::string_view text, int decimals, ParseStatus status, std::int64_t ticks = 0) {
    // An exact-size heap copy, so that AddressSanitizer sees any read past the end.
    std::unique_ptr<char[]> copy(new char[text.size()]);
    std::copy(text.begin(), text.end(), copy.get());
    const ParsedPrice got = parse_price({copy.get(), text.size()}, decimals);
    const std::string shown = std::string(text.substr(0, 60)) + (text.size() > 60 ? "..." : "");
    CHECK_MSG(got.status == status && got.ticks == ticks,
              "parse_price(\"" + shown + "\", " + std::to_string(decimals) + ") | expected " + name_of(status) +
                  " " + std::to_string(ticks) + ", got " + name_of(got.status) + " " + std::to_string(got.ticks));
}

static constexpr auto Ok = ParseStatus::Ok;
static constexpr auto Invalid = ParseStatus::Invalid;
static constexpr auto TooPrecise = ParseStatus::TooPrecise;
static constexpr auto Overflow = ParseStatus::Overflow;
static constexpr auto kMax = std::numeric_limits<std::int64_t>::max();
static constexpr auto kMin = std::numeric_limits<std::int64_t>::min();

SAMPLE("the examples from the description") {
    expect("101.25", 4, Ok, 1'012'500);
    expect("-0.5", 2, Ok, -50);
    expect("1.005", 2, TooPrecise);
    expect("1e5", 2, Invalid);
}

SAMPLE("malformed text is rejected") {
    for (const char* s : {"", "-", ".", "5.", ".5", "-.5", "+1", " 1", "1 ", "1,000", "--1", "1.2.3", "1.-2"})
        expect(s, 2, Invalid);
}

TEST("whole numbers and padded fractions") {
    expect("0", 0, Ok, 0);
    expect("7", 0, Ok, 7);
    expect("7", 3, Ok, 7000);
    expect("1.05", 2, Ok, 105);
    expect("1.5", 2, Ok, 150);
    expect("1.05", 4, Ok, 10'500);
    expect("0.0001", 4, Ok, 1);
    expect("-0.0001", 4, Ok, -1);
    expect("1.15", 2, Ok, 115);
    expect("0.29", 2, Ok, 29);
}

TEST("leading zeros, trailing zeros and negative zero") {
    expect("-0", 2, Ok, 0);
    expect("-0.00", 2, Ok, 0);
    expect("007.50", 2, Ok, 750);
    expect("1.2300", 2, Ok, 123);
    expect("5.0", 0, Ok, 5);
    expect(std::string(500, '0') + "12.5", 1, Ok, 125);
    expect("12.5" + std::string(500, '0'), 1, Ok, 125);
}

TEST("extra precision is reported, never rounded away") {
    expect("1.239", 2, TooPrecise);
    expect("0.001", 2, TooPrecise);
    expect("5.1", 0, TooPrecise);
    expect("1.2300000001", 2, TooPrecise);
    expect("1.23" + std::string(100, '0') + "1", 2, TooPrecise);
    expect("-1.999", 2, TooPrecise);
}

TEST("other characters are rejected") {
    for (char c : {'\0', '/', ':', 'a', 'e', '\n', '\t', '\xff', '\xb1'}) {
        expect(std::string("1") + c, 2, Invalid);
        expect(std::string("1.2") + c, 2, Invalid);
        expect(std::string(1, c) + "1", 2, Invalid);
    }
    expect("nan", 2, Invalid);
    expect("inf", 2, Invalid);
    expect("0x10", 2, Invalid);
}

TEST("the limits of int64_t") {
    expect("9223372036854775807", 0, Ok, kMax);
    expect("-9223372036854775808", 0, Ok, kMin);
    expect("9223372036854775808", 0, Overflow);
    expect("-9223372036854775809", 0, Overflow);
    expect("92233720368547758.07", 2, Ok, kMax);
    expect("-92233720368547758.08", 2, Ok, kMin);
    expect("92233720368547758.08", 2, Overflow);
    expect("9.223372036854775807", 18, Ok, kMax);
    expect("9.3", 18, Overflow);
    expect("10", 18, Overflow);
    expect("18446744073709551617", 0, Overflow);                     // wraps to 1 in 64 bits
    expect("340282366920938463463374607431768211457", 0, Overflow);  // wraps to 1 in 128 bits
    expect(std::string(500, '9'), 4, Overflow);
}

TEST("Invalid comes before TooPrecise, which comes before Overflow") {
    expect("99999999999999999999x", 0, Invalid);
    expect("99999999999999999999.", 0, Invalid);
    expect("1.239x", 2, Invalid);
    expect("99999999999999999999.5", 0, TooPrecise);
    expect("99999999999999999999.001", 2, TooPrecise);
}

TEST("works in a constant expression") {
    constexpr ParsedPrice p = parse_price("12.34", 3);
    CHECK_EQ(p.ticks, 12'340);
    CHECK(noexcept(parse_price("1", 0)));
}

TEST("never allocates") {
    const std::string_view text = "-123456789.12345678";
    const auto before = jh::alloc_count();
    const ParsedPrice p = parse_price(text, 8);
    const auto after = jh::alloc_count();
    CHECK_EQ(after - before, 0);
    CHECK_EQ(p.ticks, -12'345'678'912'345'678);
}

TEST("random prices survive a round trip") {
    std::mt19937_64 rng(42);
    for (int round = 0; round < 20'000; ++round) {
        const auto ticks = static_cast<std::int64_t>(rng()) >> (rng() % 64);
        const auto decimals = static_cast<std::size_t>(rng() % 19);
        std::string digits = std::to_string(ticks);
        const bool negative = digits[0] == '-';
        if (negative) digits.erase(0, 1);
        if (digits.size() <= decimals) digits.insert(0, decimals + 1 - digits.size(), '0');
        if (decimals > 0) digits.insert(digits.size() - decimals, ".");
        expect((negative ? "-" : "") + digits, static_cast<int>(decimals), Ok, ticks);
    }
}

// A slow reference for short text: check the shape, then use the digits.
static ParsedPrice reference(const std::string& s, std::size_t decimals) {
    const bool negative = !s.empty() && s[0] == '-';
    const std::string body = negative ? s.substr(1) : s;
    const auto dot = body.find('.');
    const std::string whole = body.substr(0, dot);
    std::string fraction = dot == std::string::npos ? "0" : body.substr(dot + 1);
    if (whole.empty() || fraction.empty()) return {Invalid, 0};
    if ((whole + fraction).find_first_not_of("0123456789") != std::string::npos) return {Invalid, 0};
    while (fraction.size() < decimals) fraction += '0';
    if (fraction.find_first_not_of('0', decimals) != std::string::npos) return {TooPrecise, 0};
    const long v = std::stol(whole + fraction.substr(0, decimals));
    return {Ok, negative ? -v : v};
}

TEST("random short text agrees with a simple reference") {
    std::mt19937 rng(43);
    const std::string alphabet = "000112599..-x";
    for (int round = 0; round < 50'000; ++round) {
        std::string s(rng() % 8, ' ');
        for (char& c : s) c = alphabet[rng() % alphabet.size()];
        const std::size_t decimals = rng() % 5;
        const ParsedPrice want = reference(s, decimals);
        expect(s, static_cast<int>(decimals), want.status, want.ticks);
    }
}
