#pragma once
#include <cstddef>
#include <cstdint>

inline void column_sums(const std::int32_t* m, std::size_t rows, std::size_t cols, std::int64_t* out) {
    for (std::size_t c = 0; c < cols; ++c) {
        std::int64_t sum = 0;
        for (std::size_t r = 0; r < rows; ++r) sum += m[r * cols + c];
        out[c] = sum;
    }
}
