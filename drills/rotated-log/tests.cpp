#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
using V = std::vector<std::uint64_t>;

SAMPLE("the examples") {
    CHECK_EQ(find_seq(V{7, 8, 9, 4, 5, 6}, 5), 4);
    CHECK_EQ(find_seq(V{7, 8, 9, 4, 5, 6}, 3), -1);
}

SAMPLE("tiny dumps") {
    CHECK_EQ(find_seq(V{}, 1), -1);
    CHECK_EQ(find_seq(V{3}, 3), 0);
    CHECK_EQ(find_seq(V{3}, 4), -1);
    CHECK_EQ(find_seq(V{3, 1}, 1), 1);
    CHECK_EQ(find_seq(V{1, 3}, 3), 1);
}

TEST("every size, rotation and target up to 12") {
    for (std::size_t n = 1; n <= 12; ++n)
        for (std::size_t r = 0; r < n; ++r) {
            V v(n);
            for (std::size_t i = 0; i < n; ++i) v[i] = 10 + 2 * ((i + r) % n);
            for (std::uint64_t seq = 8; seq <= 12 + 2 * n; ++seq) {
                const auto it = std::find(v.begin(), v.end(), seq);
                CHECK_MSG(find_seq(v, seq) == (it == v.end() ? -1 : it - v.begin()),
                          "wrong index for " + std::to_string(seq) + " in " + jh::show(v));
            }
        }
}

TEST("100,000 searches in 1,000,000 entries") {
    constexpr std::size_t n = 1'000'000, r = 300'000;
    V v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = (i + r) % n;
    for (std::size_t q = 0; q < 100'000; ++q) {
        const std::size_t seq = (q * 7919) % n;
        CHECK_EQ(find_seq(v, seq), static_cast<std::ptrdiff_t>((seq + n - r) % n));
    }
}
