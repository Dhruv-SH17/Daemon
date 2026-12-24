#pragma once
#include <cstddef>

inline double dot(const double* a, const double* b, std::size_t n) {
    double sum = 0;
    std::size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        sum += a[i] * b[i];
        sum += a[i + 1] * b[i + 1];
        sum += a[i + 2] * b[i + 2];
        sum += a[i + 3] * b[i + 3];
    }
    for (; i < n; ++i) sum += a[i] * b[i];
    return sum;
}
