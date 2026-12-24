#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

inline std::size_t count_byte(const char* p, std::size_t n, char c) {
    (void)p; (void)c;  // TODO
    return n + 1;
}
