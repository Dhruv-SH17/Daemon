#include "solution.hpp"
#include "harness.hpp"
#include <random>

__attribute__((noinline)) static void column_first(const std::int32_t* m, std::size_t rows, std::size_t cols, std::int64_t* out) {
    for (std::size_t c = 0; c < cols; ++c) {
        std::int64_t sum = 0;
        for (std::size_t r = 0; r < rows; ++r) sum += m[r * cols + c];
        out[c] = sum;
    }
}

SAMPLE("two rows, three columns") {
    const std::vector<std::int32_t> m{1, 2, 3, 4, 5, 6};
    std::vector<std::int64_t> out(3);
    column_sums(m.data(), 2, 3, out.data());
    CHECK_EQ(out, (std::vector<std::int64_t>{5, 7, 9}));
}

TEST("old values in out are overwritten") {
    const std::vector<std::int32_t> m{1, 2};
    std::vector<std::int64_t> out{100, 200};
    column_sums(m.data(), 1, 2, out.data());
    CHECK_EQ(out, (std::vector<std::int64_t>{1, 2}));
}

TEST("no rows, and no columns") {
    std::vector<std::int64_t> out{7, 7};
    column_sums(nullptr, 0, 2, out.data());
    CHECK_EQ(out, (std::vector<std::int64_t>{0, 0}));
    column_sums(nullptr, 5, 0, nullptr);
}

TEST("totals beyond 32 bits") {
    const std::vector<std::int32_t> m{2147483647, -2147483647 - 1, 2147483647, -2147483647 - 1, 2147483647, -2147483647 - 1};
    std::vector<std::int64_t> out(2);
    column_sums(m.data(), 3, 2, out.data());
    CHECK_EQ(out, (std::vector<std::int64_t>{6442450941, -6442450944}));
}

TEST("random shapes match the simple version") {
    std::mt19937 rng(5);
    for (int round = 0; round < 200; ++round) {
        const std::size_t rows = rng() % 20, cols = 1 + rng() % 20;
        std::vector<std::int32_t> m(rows * cols);
        for (auto& x : m) x = static_cast<std::int32_t>(rng());
        std::vector<std::int64_t> want(cols), got(cols, 99);
        column_first(m.data(), rows, cols, want.data());
        column_sums(m.data(), rows, cols, got.data());
        CHECK_EQ(got, want);
    }
}

PERF_TEST("at least twice as fast as going column by column") {
    volatile std::size_t hidden = 3000;  // the compiler can't specialise either version for this size
    const std::size_t n = hidden;
    std::vector<std::int32_t> m(n * n);
    for (std::size_t i = 0; i < m.size(); ++i) m[i] = static_cast<std::int32_t>(i % 1000);
    std::vector<std::int64_t> out(n);
    const double slow = jh::best_ns(4, [&] { column_first(m.data(), n, n, out.data()); jh::do_not_optimize(out[0]); });
    const double mine = jh::best_ns(6, [&] { column_sums(m.data(), n, n, out.data()); jh::do_not_optimize(out[0]); });
    jh::metric("column by column", slow / 1e6, "ms");
    jh::metric("yours", mine / 1e6, "ms");
    jh::metric("speed-up", slow / mine, "x");
    CHECK_MSG(slow >= 2 * mine, "less than twice as fast as going column by column");
}
