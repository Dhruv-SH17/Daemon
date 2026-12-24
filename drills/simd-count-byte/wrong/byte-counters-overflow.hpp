#pragma once
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

inline std::size_t count_byte(const char* p, std::size_t n, char c) {
    const __m256i wanted = _mm256_set1_epi8(c);
    __m256i counts = _mm256_setzero_si256();
    std::size_t i = 0;
    for (; i + 32 <= n; i += 32) {
        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + i));
        counts = _mm256_sub_epi8(counts, _mm256_cmpeq_epi8(block, wanted));  // subtracts -1 for each match
    }
    alignas(32) std::uint8_t lanes[32];
    _mm256_store_si256(reinterpret_cast<__m256i*>(lanes), counts);
    std::size_t count = 0;
    for (const std::uint8_t x : lanes) count += x;
    for (; i < n; ++i) count += p[i] == c;
    return count;
}
