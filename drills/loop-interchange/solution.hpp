#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>

inline void column_sums(const std::int32_t* m, std::size_t rows, std::size_t cols, std::int64_t* out) {
    std::fill_n(out, cols, std::int64_t{0});
    for (std::size_t r = 0; r < rows; ++r) {
        const std::int32_t* row = m + r * cols;
        for (std::size_t c = 0; c < cols; ++c) out[c] += row[c];  // both arrays move forward
    }
}
