#pragma once
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

template <class F>
std::int64_t parallel_sum(std::size_t n, unsigned threads, F f) {
    (void)n, (void)threads, (void)f;  // TODO
    return 0;
}
