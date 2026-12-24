#include "solution.hpp"
#include "harness.hpp"
#include <random>

__attribute__((noinline, optimize("no-tree-vectorize"))) static std::size_t one_at_a_time(const char* p, std::size_t n, char c) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < n; ++i) count += p[i] == c;
    return count;
}

SAMPLE("two delimiters") {
    CHECK_EQ(count_byte("35=D|55=VOD|", 12, '|'), 2u);
}

TEST("nothing to read, no matches, all matches") {
    CHECK_EQ(count_byte(nullptr, 0, 'x'), 0u);
    const std::vector<char> v(1000, 'a');
    CHECK_EQ(count_byte(v.data(), v.size(), 'b'), 0u);
    CHECK_EQ(count_byte(v.data(), v.size(), 'a'), 1000u);
}

TEST("a long buffer full of matches") {
    const std::vector<char> v(100000, '\xFF');
    CHECK_EQ(count_byte(v.data(), v.size(), '\xFF'), 100000u);
}

TEST("every length and alignment") {
    std::mt19937 rng(1);
    for (std::size_t n = 0; n <= 100; ++n)
        for (std::size_t skip : {0, 1, 7, 31}) {
            std::vector<char> v(skip + n);
            for (auto& x : v) x = static_cast<char>(rng() % 3 + 126);  // on both sides of the sign bit
            for (const int c : {126, 127, 128})
                CHECK_EQ(count_byte(v.data() + skip, n, static_cast<char>(c)), one_at_a_time(v.data() + skip, n, static_cast<char>(c)));
        }
}

PERF_TEST("at least 3 times as fast as one at a time") {
    std::vector<char> v(8192);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<char>(i * 31 % 101);
    const auto time = [&](auto f) {
        return jh::best_ns(200, [&] {
            for (int r = 0; r < 10; ++r) { jh::clobber(); jh::do_not_optimize(f(v.data(), v.size(), 'A')); }
        }) / 10 / 8192;
    };
    const double slow = time(one_at_a_time), mine = time(count_byte);
    jh::metric("one at a time", slow, "ns per byte");
    jh::metric("yours", mine, "ns per byte");
    CHECK_MSG(slow >= 3 * mine, "less than 3 times as fast as one at a time");
}
