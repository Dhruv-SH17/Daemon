#pragma once
#include <cstddef>
#include <cstdint>

constexpr std::size_t lines_touched(std::uint64_t addr, std::size_t size) {
    (void)addr; (void)size;  // TODO
    return 0;
}

constexpr std::size_t straddlers(std::uint64_t base, std::size_t elem_size, std::size_t count) {
    (void)base; (void)elem_size; (void)count;  // TODO
    return 0;
}
