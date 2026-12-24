#include "solution.hpp"
#include "harness.hpp"
#include <random>
namespace {
int slow(std::string_view a, std::string_view b) {
    if (a.empty() || b.empty()) return static_cast<int>(a.size() + b.size());
    const auto x = a.substr(1), y = b.substr(1);
    if (a[0] == b[0]) return slow(x, y);
    return 1 + std::min({slow(x, y), slow(x, b), slow(a, y)});
}
}  // namespace

SAMPLE("the examples") {
    CHECK_EQ(edit_distance("GOGL", "GOOGL"), 1);
    CHECK_EQ(edit_distance("MSFT", "MFST"), 2);
}

TEST("empty strings") {
    CHECK_EQ(edit_distance("", ""), 0);
    CHECK_EQ(edit_distance("", "IBM"), 3);
    CHECK_EQ(edit_distance("IBM", ""), 3);
}

TEST("random strings match plain recursion") {
    std::mt19937 rng(32);
    for (int round = 0; round < 2000; ++round) {
        std::string a(rng() % 7, 'A'), b(rng() % 7, 'A');
        for (char& c : a) c = static_cast<char>('A' + rng() % 3);
        for (char& c : b) c = static_cast<char>('A' + rng() % 3);
        CHECK_MSG(edit_distance(a, b) == slow(a, b), "wrong for \"" + a + "\" and \"" + b + "\": expected " + std::to_string(slow(a, b)));
    }
}

TEST("5,000 characters each") {
    std::string a(5000, 'A'), b(4000, 'A');
    CHECK_EQ(edit_distance(a, b), 1000);
    for (std::size_t i = 0; i < a.size(); i += 5) a[i] = 'B';
    CHECK_EQ(edit_distance(a, b), 1000);
    CHECK_EQ(edit_distance(std::string(5000, 'A'), std::string(5000, 'B')), 5000);
}
