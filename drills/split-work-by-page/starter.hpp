#pragma once
#include <algorithm>
#include <cstddef>

struct Range { std::size_t begin, end; };

inline Range part(std::size_t n, std::size_t elem_size, std::size_t threads, std::size_t i) {
    (void)n; (void)elem_size; (void)threads; (void)i;  // TODO
    return {0, 0};
}
