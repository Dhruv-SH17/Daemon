#include "solution.hpp"
#include "harness.hpp"
#include <random>
namespace {
void expect(const std::string& text, std::int64_t want, const Variables& vars = {}) {
    std::int64_t got = 0;
    try {
        got = Formula(text).evaluate(vars);
    } catch (const std::exception& e) {
        CHECK_MSG(false, "\"" + text.substr(0, 100) + "\" threw: " + e.what());
    }
    CHECK_MSG(got == want, "\"" + text.substr(0, 100) + "\": expected " + std::to_string(want) + ", got " + std::to_string(got));
}
void expect_bad(const std::string& text) {
    try {
        Formula f(text);
    } catch (const std::invalid_argument&) {
        return;
    }
    CHECK_MSG(false, "\"" + text + "\" is malformed, but was accepted");
}

// Builds a random formula along with its value, using no more brackets than it needs.
struct Random {
    std::mt19937 rng{57};
    std::string gap() { return rng() % 4 ? "" : " "; }
    std::pair<std::string, std::int64_t> expression(int depth) {
        auto [s, v] = term(depth);
        for (auto n = rng() % 3; n > 0; --n) {
            const auto [t, w] = term(depth);
            const bool add = rng() % 2;
            s += gap() + (add ? "+" : "-") + gap() + t;
            v = add ? v + w : v - w;
        }
        return {s, v};
    }
    std::pair<std::string, std::int64_t> term(int depth) {
        auto [s, v] = factor(depth);
        for (auto n = rng() % 3; n > 0; --n) {
            const auto [t, w] = factor(depth);
            const bool multiply = w == 0 || std::abs(v) < 1000;
            if (std::abs(v) > 1'000'000 && w != 0 && multiply) break;
            s += gap() + (multiply ? "*" : "/") + gap() + t;
            v = multiply ? v * w : v / w;
        }
        return {s, v};
    }
    std::pair<std::string, std::int64_t> factor(int depth) {
        const auto pick = depth == 0 ? 3 + rng() % 5 : rng() % 8;
        if (pick == 0) {
            const auto [s, v] = expression(depth - 1);
            return {"(" + gap() + s + ")", v};
        }
        if (pick == 1) {
            const auto [a, x] = expression(depth - 1);
            const auto [b, y] = expression(depth - 1);
            const bool low = rng() % 2;
            return {(low ? "min(" : "max(") + a + "," + gap() + b + ")", low ? std::min(x, y) : std::max(x, y)};
        }
        if (pick == 2) {
            const auto [s, v] = factor(depth - 1);
            return {"-" + gap() + s, -v};
        }
        if (pick == 3) return {"x", 7};
        const auto v = static_cast<std::int64_t>(rng() % 12);
        return {std::to_string(v), v};
    }
};
}  // namespace

SAMPLE("the examples") {
    const Formula f("(bid + ask) / 2 - fee");
    CHECK_EQ(f.evaluate({{"bid", 100}, {"ask", 104}, {"fee", 1}}), 101);
    CHECK_EQ(f.evaluate({{"bid", 10}, {"ask", 13}, {"fee", 0}}), 11);
    expect("10 - 3 - 2", 5);
    expect("max(2, 3) * -4", -12);
}

SAMPLE("malformed formulas") {
    for (const char* s : {"2 +", "", "(1", "1)", "1 2", "* 3"}) expect_bad(s);
}

SAMPLE("errors when evaluating") {
    CHECK_THROWS_AS(Formula("a + 1").evaluate({}), std::out_of_range);
    CHECK_THROWS_AS(Formula("1 / (2 - 2)").evaluate({}), std::domain_error);
}

TEST("precedence and associativity") {
    expect("2 + 3 * 4", 14);
    expect("(2 + 3) * 4", 20);
    expect("100 / 10 / 5", 2);
    expect("7 / 2 * 2", 6);
    expect("2 * 7 / 4", 3);
    expect("1 - 2 * 3 - 4", -9);
}

TEST("unary minus") {
    expect("-5", -5);
    expect("--5", 5);
    expect("- - - 5", -5);
    expect("2 * -3", -6);
    expect("2 - -3", 5);
    expect("-7 / 2", -3);
    expect("-(2 + 3) * 2", -10);
    expect("-min(1, 2)", -1);
    expect("10 / -3", -3);
}

TEST("names") {
    expect("_a1+B_2", 3, {{"_a1", 1}, {"B_2", 2}});
    expect("minimum + maxx", 9, {{"minimum", 4}, {"maxx", 5}});
    expect("x * x - x", 6, {{"x", 3}, {"unused", 1}});
    expect("min(max(1, 5), 3) + max(min(1, 5), -3)", 4);
    expect("  min ( 1 , 2 )  ", 1);
}

TEST("more malformed formulas") {
    for (const char* s : {" ", "()", "+1", "1 + + 2", "1 +* 2", "2x", "x y", "1 (2)", "x(1)", "min", "min + 1", "min(1)", "min(1, 2, 3)", "min(, 1)",
                          "max(1 2)", "1, 2", "(1, 2)", "1 $ 2", "3 -", "-", "(1 + 2))", "((1 + 2)", "1.5", "a..b", "1\t+ 2 @"})
        expect_bad(s);
    expect_bad(std::string("1\0", 2));
}

TEST("the original text can be destroyed") {
    auto text = std::make_unique<std::string>("price_of_something_long * 2 + another_long_name");
    const Formula f(*text);
    text.reset();
    CHECK_EQ(f.evaluate({{"price_of_something_long", 4}, {"another_long_name", 1}}), 9);
}

TEST("copies work independently") {
    auto a = std::make_unique<Formula>("x + 1");
    const Formula b = *a;
    a.reset();
    CHECK_EQ(b.evaluate({{"x", 1}}), 2);
}

TEST("random formulas") {
    Random r;
    for (int i = 0; i < 5000; ++i) {
        const auto [s, v] = r.expression(3);
        expect(s, v, {{"x", 7}});
    }
}

TEST("300,000 characters") {
    std::string s = "1";
    while (s.size() < 299'990) s += "+2-1";
    expect(s, 1 + static_cast<std::int64_t>((s.size() - 1) / 4));
    std::string t = "0";
    while (t.size() < 299'990) t += "-1*x";
    expect(t, -static_cast<std::int64_t>((t.size() - 1) / 4) * 2, {{"x", 2}});
}

TEST("nested 1,000 deep") {
    expect(std::string(1000, '(') + "7" + std::string(1000, ')'), 7);
    expect(std::string(1000, '-') + "7", 7);
    std::string s = "1";
    for (int i = 0; i < 1000; ++i) s = "max(" + s + ",2)";
    expect(s, 2);
    expect_bad(std::string(1000, '(') + "7" + std::string(999, ')'));
}
