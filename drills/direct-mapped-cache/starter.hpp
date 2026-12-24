#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

inline std::size_t count_misses(std::span<const std::uint64_t> trace, std::size_t slots, std::size_t line_size) {
    (void)trace; (void)slots; (void)line_size;  // TODO
    return 0;
}
