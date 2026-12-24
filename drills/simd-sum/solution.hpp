#pragma once
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

inline std::int64_t sum(const std::int32_t* p, std::size_t n) {
    const auto load4 = [p](std::size_t i) {  // four values, widened to 64 bits
        return _mm256_cvtepi32_epi64(_mm_loadu_si128(reinterpret_cast<const __m128i*>(p + i)));
    };
    __m256i a = _mm256_setzero_si256(), b = a;
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        a = _mm256_add_epi64(a, load4(i));
        b = _mm256_add_epi64(b, load4(i + 4));
    }
    alignas(32) std::int64_t lanes[4];
    _mm256_store_si256(reinterpret_cast<__m256i*>(lanes), _mm256_add_epi64(a, b));
    std::int64_t total = lanes[0] + lanes[1] + lanes[2] + lanes[3];
    for (; i < n; ++i) total += p[i];
    return total;
}
