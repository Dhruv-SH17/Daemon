#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>
using V = std::vector<std::string>;
namespace {
void expect(const V& tape, const V& basket, Stretch want) {
    const Stretch got = cover(tape, basket);
    const auto text = [](Stretch s) { return "{" + std::to_string(s.first) + ", " + std::to_string(s.length) + "}"; };
    CHECK_MSG(got == want, "tape " + jh::show(tape) + ", basket " + jh::show(basket) + ": expected " + text(want) + ", got " + text(got));
}
}  // namespace

SAMPLE("the examples") {
    expect({"A", "B", "X", "A", "C", "B"}, {"A", "B", "C"}, {3, 3});
    expect({"A", "B", "A"}, {"A", "A"}, {0, 3});
    expect({"A"}, {"B"}, {0, 0});
}

TEST("the first of several shortest stretches") {
    expect({"A", "B", "A", "B"}, {"B", "A"}, {0, 2});
    expect({}, {"A"}, {0, 0});
    expect({"X", "A", "A"}, {"A"}, {1, 1});
}

TEST("random tapes match a full search") {
    std::mt19937 rng(8);
    for (int round = 0; round < 3000; ++round) {
        V tape(rng() % 12), basket(1 + rng() % 4);
        for (auto& s : tape) s = std::string(1, static_cast<char>('A' + rng() % 4));
        for (auto& s : basket) s = std::string(1, static_cast<char>('A' + rng() % 3));
        std::map<std::string, int> need;
        for (const auto& s : basket) ++need[s];
        Stretch want{0, 0};
        for (std::size_t len = 1; len <= tape.size() && !want.length; ++len)
            for (std::size_t i = 0; i + len <= tape.size() && !want.length; ++i) {
                auto left = need;
                for (std::size_t j = i; j < i + len; ++j) --left[tape[j]];
                bool ok = true;
                for (const auto& [s, n] : left) ok = ok && n <= 0;
                if (ok) want = {i, len};
            }
        expect(tape, basket, want);
    }
}

TEST("100,000 trades and a large basket") {
    V tape(100'000), basket;
    for (std::size_t i = 0; i < tape.size(); ++i) tape[i] = "S" + std::to_string(i % 20'000);
    for (int i = 0; i < 20'000; ++i) basket.push_back("S" + std::to_string(i));
    expect(tape, basket, {0, 20'000});
}
