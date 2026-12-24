#include "solution.hpp"
#include "harness.hpp"

__attribute__((noinline)) static void simple(const double* in, std::size_t rows, std::size_t cols, double* out) {
    for (std::size_t r = 0; r < rows; ++r)
        for (std::size_t c = 0; c < cols; ++c) out[c * rows + r] = in[r * cols + c];
}

static void check_shape(std::size_t rows, std::size_t cols) {
    std::vector<double> in(rows * cols), out(rows * cols, -1), want(rows * cols);
    for (std::size_t i = 0; i < in.size(); ++i) in[i] = static_cast<double>(i);
    simple(in.data(), rows, cols, want.data());
    transpose(in.data(), rows, cols, out.data());
    for (std::size_t i = 0; i < out.size(); ++i)
        if (out[i] != want[i])
            CHECK_MSG(false, "wrong value at out[" + std::to_string(i) + "] for " + std::to_string(rows) + " rows and " + std::to_string(cols) + " columns");
}

SAMPLE("two rows, three columns") {
    const std::vector<double> in{1, 2, 3, 4, 5, 6};
    std::vector<double> out(6);
    transpose(in.data(), 2, 3, out.data());
    CHECK_EQ(out, (std::vector<double>{1, 4, 2, 5, 3, 6}));
}

TEST("every shape from 0 x 0 to 40 x 40") {
    for (std::size_t r = 0; r <= 40; ++r)
        for (std::size_t c = 0; c <= 40; ++c) check_shape(r, c);
}

TEST("larger shapes that don't fit whole tiles") {
    check_shape(64, 64);
    check_shape(129, 257);
    check_shape(1, 1000);
    check_shape(1000, 1);
    check_shape(300, 131);
}

PERF_TEST("at least 1.5 times as fast as the simple loop") {
    const std::size_t n = 2048;
    std::vector<double> in(n * n, 1.5), out(n * n);
    const double slow = jh::best_ns(5, [&] { simple(in.data(), n, n, out.data()); jh::do_not_optimize(out[1]); });
    const double mine = jh::best_ns(8, [&] { transpose(in.data(), n, n, out.data()); jh::do_not_optimize(out[1]); });
    jh::metric("simple", slow / 1e6, "ms");
    jh::metric("yours", mine / 1e6, "ms");
    jh::metric("speed-up", slow / mine, "x");
    CHECK_MSG(slow >= 1.5 * mine, "less than 1.5 times as fast as the simple loop");
}
