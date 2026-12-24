#include "solution.hpp"
#include "harness.hpp"
#include <random>
namespace {
// v[0] is the root, and parent[i] < i. Returns the parents.
std::vector<int> grow(std::vector<Desk>& v, std::mt19937& rng) {
    std::vector<int> parent(v.size(), -1);
    for (std::size_t i = 0; i < v.size(); ++i) v[i].id = static_cast<int>(rng() % 3);
    for (std::size_t i = 1; i < v.size();) {
        const std::size_t p = rng() % i;
        Desk*& slot = rng() % 2 ? v[p].left : v[p].right;
        if (slot) continue;
        slot = &v[i];
        parent[i++] = static_cast<int>(p);
    }
    return parent;
}
}  // namespace

SAMPLE("the example") {
    Desk d4{4}, d5{5}, d3{3}, d2{2, &d4, &d5}, d1{1, &d2, &d3};
    CHECK_MSG(common_desk(&d1, &d4, &d5) == &d2, "4 and 5 meet at 2");
    CHECK_MSG(common_desk(&d1, &d2, &d5) == &d2, "2 is above 5, so the answer is 2");
    CHECK_MSG(common_desk(&d1, &d5, &d3) == &d1, "5 and 3 meet at 1");
}

SAMPLE("the same desk twice") {
    Desk b{2}, a{1, &b};
    CHECK(common_desk(&a, &b, &b) == &b);
    CHECK(common_desk(&a, &a, &a) == &a);
}

TEST("every pair in random trees") {
    std::mt19937 rng(24);
    for (int round = 0; round < 300; ++round) {
        std::vector<Desk> v(1 + rng() % 12);
        const auto parent = grow(v, rng);
        for (std::size_t a = 0; a < v.size(); ++a)
            for (std::size_t b = 0; b < v.size(); ++b) {
                int x = static_cast<int>(a), y = static_cast<int>(b);
                while (x != y) (x > y ? x : y) = parent[static_cast<std::size_t>(x > y ? x : y)];
                CHECK_MSG(common_desk(&v[0], &v[a], &v[b]) == &v[static_cast<std::size_t>(x)], "wrong desk in a random tree");
            }
    }
}

TEST("10,000 levels") {
    std::vector<Desk> v(10'001);
    for (std::size_t i = 0; i + 2 < v.size(); ++i) v[i].left = &v[i + 1];
    v[5'000].right = &v[10'000];
    CHECK(common_desk(&v[0], &v[9'999], &v[10'000]) == &v[5'000]);
}
