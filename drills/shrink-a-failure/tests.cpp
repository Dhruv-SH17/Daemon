#include "solution.hpp"
#include "harness.hpp"
#include <numeric>
#include <random>

using List = std::vector<int>;
using Fails = std::function<bool(const List&)>;

// Checks the result against the rules, and returns how many times `fails` was called.
int check_shrink(const List& input, const Fails& fails, List* out = nullptr) {
    int calls = 0;
    const List got = shrink(input, [&](const List& l) { ++calls; return fails(l); });
    CHECK_MSG(fails(got), "the result " + jh::show(got) + " doesn't fail");
    auto it = input.begin();
    for (int x : got) {
        it = std::find(it, input.end(), x);
        CHECK_MSG(it != input.end(), "the result " + jh::show(got) + " isn't the input with items removed");
        ++it;
    }
    for (std::size_t i = 0; i < got.size(); ++i) {
        List fewer = got;
        fewer.erase(fewer.begin() + static_cast<std::ptrdiff_t>(i));
        CHECK_MSG(!fails(fewer), "not minimal: " + jh::show(got) + " still fails without item " + std::to_string(i));
    }
    if (out) *out = got;
    return calls;
}

bool three_then_seven(const List& l) {
    auto it = std::find(l.begin(), l.end(), 3);
    return std::find(it, l.end(), 7) != l.end();
}

SAMPLE("the example") {
    List got;
    check_shrink({1, 3, 5, 5, 7, 2}, three_then_seven, &got);
    CHECK_EQ(got, (List{3, 7}));
}

SAMPLE("one bad item") {
    List got;
    check_shrink({4, 9, 4}, [](const List& l) { return std::count(l.begin(), l.end(), 9) > 0; }, &got);
    CHECK_EQ(got, (List{9}));
}

TEST("everything is needed, and nothing is") {
    List got;
    check_shrink({1, 2, 3}, [](const List& l) { return l.size() == 3; }, &got);
    CHECK_EQ(got, (List{1, 2, 3}));
    check_shrink({1, 2, 3}, [](const List&) { return true; }, &got);
    CHECK_EQ(got, List{});
    check_shrink({}, [](const List&) { return true; }, &got);
    CHECK_EQ(got, List{});
}

TEST("removing one item makes another removable") {
    // Fails if it has a 9, and at least as many 2s as 1s.
    const Fails fails = [](const List& l) {
        return std::count(l.begin(), l.end(), 9) > 0 && std::count(l.begin(), l.end(), 1) <= std::count(l.begin(), l.end(), 2);
    };
    check_shrink({2, 1, 9}, fails);
    check_shrink({2, 2, 1, 1, 9, 2, 1}, fails);
}

TEST("random lists and rules") {
    std::mt19937 rng(3);
    for (int round = 0; round < 300; ++round) {
        List input(rng() % 30);
        for (int& x : input) x = static_cast<int>(rng() % 6);
        const int k = static_cast<int>(rng() % 12) + 1;
        const Fails rules[] = {
            [k](const List& l) { return std::accumulate(l.begin(), l.end(), 0) >= k; },
            three_then_seven,
            [](const List& l) { return std::count(l.begin(), l.end(), 1) <= std::count(l.begin(), l.end(), 2) && std::count(l.begin(), l.end(), 3) > 0; },
            [k](const List& l) { return std::adjacent_find(l.begin(), l.end()) != l.end() && l.size() >= static_cast<std::size_t>(k % 4); },
        };
        const Fails& f = rules[rng() % 4];
        if (f(input)) check_shrink(input, f);
    }
}

TEST("few calls when one item of 4,096 is to blame") {
    for (int bad : {0, 1, 1000, 2047, 2048, 4095}) {
        List input(4096);
        std::iota(input.begin(), input.end(), 0);
        const int calls = check_shrink(input, [bad](const List& l) { return std::find(l.begin(), l.end(), bad) != l.end(); });
        CHECK_MSG(calls <= 200, "called fails " + std::to_string(calls) + " times, and the limit is 200");
    }
}
