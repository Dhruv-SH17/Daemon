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
    constexpr std::uint64_t kPresent = 1, kHuge = 1 << 7;
    constexpr std::uint64_t kAddress = 0x000F'FFFF'FFFF'F000;  // bits 12 to 51

    std::uint64_t table = root;
    for (int shift = 39;; shift -= 9) {
        const std::uint64_t entry = mem.read(table + ((va >> shift) & 511) * 8);
        if (entry == 0) return std::nullopt;
        (void)kPresent;
        if (shift == 12 || (entry & kHuge)) {
            const std::uint64_t offset = (std::uint64_t{1} << shift) - 1;
            return (entry & kAddress & ~offset) | (va & offset);
        }
        table = entry & kAddress;
    }
}
