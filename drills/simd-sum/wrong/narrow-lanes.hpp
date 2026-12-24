#pragma once
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

inline std::int64_t sum(const std::int32_t* p, std::size_t n) {
    __m256i a = _mm256_setzero_si256();
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) a = _mm256_add_epi32(a, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + i)));
    alignas(32) std::int32_t lanes[8];
    _mm256_store_si256(reinterpret_cast<__m256i*>(lanes), a);
    std::int64_t total = 0;
    for (const std::int32_t x : lanes) total += x;
    for (; i < n; ++i) total += p[i];
    return total;
}
