#include "solution.hpp"
#include "harness.hpp"

static std::string outcome(std::string_view text) {
    auto r = parse_quantity(text);
    if (r) return std::to_string(*r);
    switch (r.error()) {
        case ParseError::empty: return "empty";
        case ParseError::not_a_number: return "not_a_number";
        case ParseError::out_of_range: return "out_of_range";
    }
    return "?";
}

SAMPLE("the examples") {
    CHECK_EQ(outcome("250"), "250");
    CHECK_EQ(outcome(""), "empty");
    CHECK_EQ(outcome("-5"), "not_a_number");
    CHECK_EQ(outcome("99999999999"), "out_of_range");
}

TEST("the limits") {
    CHECK_EQ(outcome("0"), "out_of_range");
    CHECK_EQ(outcome("1"), "1");
    CHECK_EQ(outcome("1000000"), "1000000");
    CHECK_EQ(outcome("1000001"), "out_of_range");
    CHECK_EQ(outcome("0007"), "7");
}

TEST("anything but digits") {
    for (std::string_view s : {" 5", "5 ", "+5", "1x", "x1", "1.5", "1,000", "-", "-0", "0x10"}) CHECK_EQ(outcome(s), "not_a_number");
}

TEST("a bad character counts before the size") {
    CHECK_EQ(outcome("99999999999x"), "not_a_number");
    CHECK_EQ(outcome("-99999999999"), "not_a_number");
    CHECK_EQ(outcome("0x"), "not_a_number");
}

TEST("doesn't read past the view") {
    std::string buffer = "12345";
    CHECK_EQ(outcome(std::string_view(buffer).substr(0, 2)), "12");
    std::vector<char> exact{'4', '2'};
    CHECK_EQ(outcome({exact.data(), 2}), "42");
}
