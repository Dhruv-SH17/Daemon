#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

struct PhysicalMemory {
    std::vector<std::uint64_t> words;
    mutable int reads = 0;

    std::uint64_t read(std::uint64_t address) const {
        ++reads;
        return words.at(static_cast<std::size_t>(address / 8));
    }
};

inline std::optional<std::uint64_t> translate(const PhysicalMemory& mem, std::uint64_t root, std::uint64_t va) {
    (void)mem; (void)root; (void)va;  // TODO
    return std::nullopt;
}
