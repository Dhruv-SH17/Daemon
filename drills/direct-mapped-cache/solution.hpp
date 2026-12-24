#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

inline std::size_t count_misses(std::span<const std::uint64_t> trace, std::size_t slots, std::size_t line_size) {
    struct Slot {
        std::uint64_t line = 0;
        bool valid = false;  // tells an empty slot from one that holds line 0
    };
    std::vector<Slot> cache(slots);
    std::size_t misses = 0;
    for (const std::uint64_t addr : trace) {
        const std::uint64_t line = addr / line_size;
        Slot& s = cache[line % slots];
        if (!s.valid || s.line != line) {
            s = {line, true};
            ++misses;
        }
    }
    return misses;
}
