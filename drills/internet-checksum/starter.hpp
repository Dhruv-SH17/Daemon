#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

inline std::uint16_t internet_checksum(std::span<const std::byte> data) {
    (void)data;  // TODO
    return 0;
}

inline bool checksum_ok(std::span<const std::byte> data) {
    (void)data;  // TODO
    return false;
}
