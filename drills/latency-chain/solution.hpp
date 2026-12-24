#pragma once
#include <cstddef>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

inline std::vector<std::uint32_t> make_chain(std::size_t n, std::mt19937_64& rng) {
    std::vector<std::uint32_t> next(n);
    for (std::size_t i = 0; i < n; ++i) next[i] = static_cast<std::uint32_t>(i);
    // Sattolo's algorithm: j is always below i, which guarantees a single cycle.
    for (std::size_t i = n - 1; i > 0; --i) {
        const std::size_t j = std::uniform_int_distribution<std::size_t>(0, i - 1)(rng);
        std::swap(next[i], next[j]);
    }
    return next;
}

inline std::uint32_t follow(const std::vector<std::uint32_t>& next, std::size_t steps) {
    std::uint32_t i = 0;
    while (steps--) i = next[i];
    return i;
}
