#include "solution.hpp"
#include "harness.hpp"
SAMPLE("the examples") {
    CHECK_EQ(first_error("{a: [1, 2]}"), -1);
    CHECK_EQ(first_error("([)]"), 2);
    CHECK_EQ(first_error("(()"), 3);
}

TEST("edges") {
    CHECK_EQ(first_error(""), -1);
    CHECK_EQ(first_error("no brackets"), -1);
    CHECK_EQ(first_error("]"), 0);
    CHECK_EQ(first_error("()}"), 2);
    CHECK_EQ(first_error("(]"), 1);
    CHECK_EQ(first_error("{[()()]}[]"), -1);
    CHECK_EQ(first_error("{[(x)]"), 6);
}

TEST("1,000,000 characters, nested half that deep") {
    std::string s(500'000, '[');
    s += std::string(500'000, ']');
    CHECK_EQ(first_error(s), -1);
    s[700'000] = ')';
    CHECK_EQ(first_error(s), 700'000);
}
