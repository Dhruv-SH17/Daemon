#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <vector>

namespace {
using Matrix = std::vector<double>;

// The textbook i-j-k order, which walks down a column of b.
__attribute__((noinline, noclone)) void naive(const double* a, const double* b, double* c, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) {
            double sum = 0;
            for (std::size_t k = 0; k < n; ++k) sum += a[i * n + k] * b[k * n + j];
            c[i * n + j] = sum;
        }
}

// Called like the baseline: not inlined, and with a size the compiler can't see.
__attribute__((noinline, noclone)) void yours(const double* a, const double* b, double* c, std::size_t n) {
    multiply(a, b, c, n);
}

// Small whole numbers, so every sum is exact in any order.
Matrix random_matrix(std::size_t n, std::mt19937& rng) {
    Matrix m(n * n);
    for (double& x : m) x = static_cast<double>(static_cast<int>(rng() % 201) - 100);
    return m;
}

void compare(const Matrix& got, const Matrix& want, std::size_t n) {
    for (std::size_t i = 0; i < n * n; ++i)
        CHECK_MSG(got[i] == want[i], "n = " + std::to_string(n) + ", row " + std::to_string(i / n) + ", column " +
                                         std::to_string(i % n) + ": expected " + jh::show(want[i]) + ", got " + jh::show(got[i]));
}
}  // namespace

SAMPLE("a 2 x 2 product") {
    const Matrix a{1, 2, 3, 4}, b{5, 6, 7, 8};
    Matrix c(4);
    multiply(a.data(), b.data(), c.data(), 2);
    CHECK_EQ(c, (Matrix{19, 22, 43, 50}));
}

SAMPLE("old contents of c are overwritten") {
    const Matrix a{1, 0, 0, 1}, b{5, 6, 7, 8};
    Matrix c(4, 1000.0);
    multiply(a.data(), b.data(), c.data(), 2);
    CHECK_EQ(c, b);
}

TEST("empty and 1 x 1 matrices") {
    multiply(nullptr, nullptr, nullptr, 0);
    const double a = 3, b = -4;
    double c = 99;
    multiply(&a, &b, &c, 1);
    CHECK_EQ(c, -12.0);
}

TEST("every size from 1 to 70") {
    std::mt19937 rng(23);
    for (std::size_t n = 1; n <= 70; ++n) {
        const Matrix a = random_matrix(n, rng), b = random_matrix(n, rng);
        Matrix want(n * n), got(n * n, -1.0);
        naive(a.data(), b.data(), want.data(), n);
        multiply(a.data(), b.data(), got.data(), n);
        compare(got, want, n);
    }
}

TEST("larger sizes on both sides of common block sizes") {
    std::mt19937 rng(24);
    for (std::size_t n : {96, 127, 128, 129, 200, 257}) {
        const Matrix a = random_matrix(n, rng), b = random_matrix(n, rng);
        Matrix want(n * n), got(n * n, -1.0);
        naive(a.data(), b.data(), want.data(), n);
        multiply(a.data(), b.data(), got.data(), n);
        compare(got, want, n);
    }
}

TEST("the inputs are unchanged") {
    std::mt19937 rng(25);
    const Matrix a = random_matrix(40, rng), b = random_matrix(40, rng);
    Matrix a2 = a, b2 = b, c(1600);
    multiply(a2.data(), b2.data(), c.data(), 40);
    compare(a2, a, 40);
    compare(b2, b, 40);
}

PERF_TEST("512 x 512, against the i-j-k order") {
    volatile std::size_t hidden = 512;
    const std::size_t n = hidden;
    std::mt19937 rng(26);
    const Matrix a = random_matrix(n, rng), b = random_matrix(n, rng);
    Matrix want(n * n), got(n * n);
    double base = 1e300, mine = 1e300;
    for (int round = 0; round < 4; ++round) {  // take turns, so other load on the machine affects both
        base = std::min(base, jh::best_ns(1, [&] { naive(a.data(), b.data(), want.data(), n); jh::clobber(); }));
        mine = std::min(mine, jh::best_ns(1, [&] { yours(a.data(), b.data(), got.data(), n); jh::clobber(); }));
    }
    compare(got, want, n);
    jh::metric("i-j-k", base / 1e6, "ms");
    jh::metric("yours", mine / 1e6, "ms");
    jh::metric("speed-up", base / mine, "x");
    CHECK_MSG(base / mine > 1.8, "less than 1.8x as fast as the i-j-k order");
}
