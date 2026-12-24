#pragma once
#include <cstddef>
#include <cstdint>

inline std::uintptr_t align_up(std::uintptr_t address, std::size_t align) {
    return (address + align - 1) & ~(static_cast<std::uintptr_t>(align) - 1);
}

inline void* carve(std::byte*& cursor, std::byte* end, std::size_t size, std::size_t align) {
    const auto address = reinterpret_cast<std::uintptr_t>(cursor);
    const std::size_t padding = align_up(address, align) - address;
    const auto room = static_cast<std::size_t>(end - cursor);
    if (padding > room || size > room - padding) return nullptr;  // subtracting can't overflow here
    std::byte* start = cursor + padding;
    cursor = start + size;
    return start;
}
