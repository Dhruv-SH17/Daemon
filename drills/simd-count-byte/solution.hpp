#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

inline std::size_t count_byte(const char* p, std::size_t n, char c) {
    const __m256i wanted = _mm256_set1_epi8(c);
    std::size_t count = 0, i = 0;
    for (; i + 32 <= n; i += 32) {
        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + i));
        const auto mask = static_cast<std::uint32_t>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(block, wanted)));
        count += static_cast<std::size_t>(std::popcount(mask));
    }
    for (; i < n; ++i) count += p[i] == c;
    return count;
}
