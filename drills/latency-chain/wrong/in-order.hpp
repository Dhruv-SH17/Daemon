#pragma once
#include <cstddef>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

inline std::vector<std::uint32_t> make_chain(std::size_t n, std::mt19937_64& rng) {
    std::vector<std::uint32_t> next(n);
    (void)rng;
    for (std::size_t i = 0; i < n; ++i) next[i] = static_cast<std::uint32_t>((i + 1) % n);
    return next;
}

inline std::uint32_t follow(const std::vector<std::uint32_t>& next, std::size_t steps) {
    std::uint32_t i = 0;
    while (steps--) i = next[i];
    return i;
}
