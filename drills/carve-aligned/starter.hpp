#pragma once
#include <cstddef>
#include <cstdint>

inline std::uintptr_t align_up(std::uintptr_t address, std::size_t align) {
    (void)align;  // TODO
    return address;
}

inline void* carve(std::byte*& cursor, std::byte* end, std::size_t size, std::size_t align) {
    (void)cursor, (void)end, (void)size, (void)align;  // TODO
    return nullptr;
}
