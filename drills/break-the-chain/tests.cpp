#include "solution.hpp"
#include "harness.hpp"
#include <random>

__attribute__((noinline)) static double one_total(const double* a, const double* b, std::size_t n) {
    double sum = 0;
    for (std::size_t i = 0; i < n; ++i) sum += a[i] * b[i];
    return sum;
}

SAMPLE("three elements") {
    const std::vector<double> a{1, 2, 3}, b{4, 5, 6};
    CHECK_EQ(dot(a.data(), b.data(), 3), 32.0);
}

TEST("every length from 0 to 70") {
    std::mt19937 rng(1);
    for (std::size_t n = 0; n <= 70; ++n) {
        std::vector<double> a(n), b(n);
        for (auto& x : a) x = static_cast<double>(static_cast<int>(rng() % 201) - 100);
        for (auto& x : b) x = static_cast<double>(static_cast<int>(rng() % 201) - 100);
        CHECK_EQ(dot(a.data(), b.data(), n), one_total(a.data(), b.data(), n));
    }
}

PERF_TEST("at least 1.7 times as fast as one total") {
    std::vector<double> a(2048), b(2048);
    for (std::size_t i = 0; i < a.size(); ++i) { a[i] = static_cast<double>(i % 7); b[i] = static_cast<double>(i % 5); }
    const auto time = [&](auto f) {
        return jh::best_ns(200, [&] {
            for (int r = 0; r < 20; ++r) { jh::clobber(); jh::do_not_optimize(f(a.data(), b.data(), a.size())); }
        }) / 20;
    };
    const double slow = time(one_total), mine = time(dot);
    jh::metric("one total", slow / 2048, "ns per element");
    jh::metric("yours", mine / 2048, "ns per element");
    CHECK_MSG(slow >= 1.7 * mine, "less than 1.7 times as fast as a loop with one total");
}
