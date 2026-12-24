#pragma once
#include <cstddef>
#include <cstdint>

constexpr std::size_t lines_touched(std::uint64_t addr, std::size_t size) {
    if (size == 0) return 0;
    (void)addr;
    return (size + 63) / 64;
}

constexpr std::size_t straddlers(std::uint64_t base, std::size_t elem_size, std::size_t count) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < count; ++i) n += lines_touched(base + i * elem_size, elem_size) > 1;
    return n;
}
