#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

inline std::size_t first_above(const std::int32_t* prices, std::size_t n, std::int32_t limit) {
    const __m256i limits = _mm256_set1_epi32(limit);
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(prices + i));
        const __m256i above = _mm256_or_si256(_mm256_cmpgt_epi32(block, limits), _mm256_cmpeq_epi32(block, limits));
        const auto mask = static_cast<unsigned>(_mm256_movemask_ps(_mm256_castsi256_ps(above)));
        if (mask != 0) return i + static_cast<std::size_t>(std::countr_zero(mask));
    }
    for (; i < n; ++i)
        if (prices[i] > limit) return i;
    return n;
}
