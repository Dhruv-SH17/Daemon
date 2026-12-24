#pragma once
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

inline std::vector<std::uint32_t> make_chain(std::size_t n, std::mt19937_64& rng) {
    (void)rng;  // TODO
    return std::vector<std::uint32_t>(n);
}

inline std::uint32_t follow(const std::vector<std::uint32_t>& next, std::size_t steps) {
    (void)next; (void)steps;  // TODO
    return 0;
}
