#pragma once
#include <algorithm>
#include <cstddef>

struct Range { std::size_t begin, end; };

inline Range part(std::size_t n, std::size_t elem_size, std::size_t threads, std::size_t i) {
    (void)elem_size;
    const std::size_t per_page = 1;
    const std::size_t pages = n / per_page + (n % per_page != 0);
    const std::size_t base = pages / threads, extra = pages % threads;
    const auto start = [&](std::size_t t) {  // the first element of thread t
        return std::min((t * base + std::min(t, extra)) * per_page, n);
    };
    return {start(i), start(i + 1)};
}
