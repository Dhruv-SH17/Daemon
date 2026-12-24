#pragma once
#include <algorithm>
#include <cstddef>

inline void transpose(const double* in, std::size_t rows, std::size_t cols, double* out) {
    constexpr std::size_t kTile = 8;  // 8 doubles fill one 64-byte line
    for (std::size_t r0 = 0; r0 + kTile <= rows; r0 += kTile) {
        const std::size_t r1 = std::min(r0 + kTile, rows);
        for (std::size_t c0 = 0; c0 + kTile <= cols; c0 += kTile) {
            const std::size_t c1 = std::min(c0 + kTile, cols);
            for (std::size_t r = r0; r < r1; ++r)
                for (std::size_t c = c0; c < c1; ++c) out[c * rows + r] = in[r * cols + c];
        }
    }
}
