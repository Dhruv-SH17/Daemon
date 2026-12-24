#pragma once
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

inline std::vector<double> expected_steps(const std::vector<std::vector<double>>& p,
                                          const std::vector<bool>& target) {
    const std::size_t n = p.size();
    // Row s says: E(s) - sum of p[s][t] E(t) = 1. For a target: E(s) = 0. The last column is the right side.
    std::vector<std::vector<double>> a(n, std::vector<double>(n + 1, 0.0));
    for (std::size_t s = 0; s < n; ++s) {
        a[s][s] = 1;
        if (target[s]) continue;
        for (std::size_t t = 0; t < n; ++t) if (t != s) a[s][t] -= p[s][t];
        a[s][n] = 1;
    }
    for (std::size_t c = 0; c < n; ++c) {
        std::size_t best = c;
        for (std::size_t r = c + 1; r < n; ++r)
            if (std::abs(a[r][c]) > std::abs(a[best][c])) best = r;
        std::swap(a[c], a[best]);
        for (std::size_t r = c + 1; r < n; ++r) {
            const double m = a[r][c] / a[c][c];
            if (m == 0) continue;
            for (std::size_t k = c; k <= n; ++k) a[r][k] -= m * a[c][k];
        }
    }
    std::vector<double> e(n);
    for (std::size_t s = n; s-- > 0;) {
        double sum = a[s][n];
        for (std::size_t t = s + 1; t < n; ++t) sum -= a[s][t] * e[t];
        e[s] = sum / a[s][s];
    }
    return e;
}
