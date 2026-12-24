#pragma once
#include <algorithm>
#include <cstddef>

inline void multiply(const double* a, const double* b, double* c, std::size_t n) {
    std::fill_n(c, n * n, 0.0);
    for (std::size_t j = 0; j < n; ++j)
        for (std::size_t k = 0; k < n; ++k)
            for (std::size_t i = 0; i < n; ++i) c[i * n + j] += a[i * n + k] * b[k * n + j];
}
