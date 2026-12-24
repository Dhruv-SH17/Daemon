#pragma once
#include <algorithm>
#include <cstddef>

inline void multiply(const double* a, const double* b, double* c, std::size_t n) {
    // One tile of b is kBlock x kBlock doubles: 128 KiB, which fits in a typical L2 cache.
    constexpr std::size_t kBlock = 128;

    std::fill_n(c, n * n, 0.0);
    for (std::size_t kk = 0; kk + kBlock <= n; kk += kBlock) {
        const std::size_t k_end = std::min(kk + kBlock, n);
        for (std::size_t jj = 0; jj < n; jj += kBlock) {
            const std::size_t j_end = std::min(jj + kBlock, n);
            for (std::size_t i = 0; i < n; ++i) {
                double* const row_c = c + i * n;
                for (std::size_t k = kk; k < k_end; ++k) {
                    const double x = a[i * n + k];
                    const double* const row_b = b + k * n;
                    for (std::size_t j = jj; j < j_end; ++j) row_c[j] += x * row_b[j];
                }
            }
        }
    }
}
