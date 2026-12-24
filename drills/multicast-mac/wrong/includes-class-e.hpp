#pragma once
#include <array>
#include <cstdint>
#include <vector>

inline bool is_multicast(std::uint32_t ip) { return ip >> 28 >= 0b1110; }

inline std::array<std::uint8_t, 6> multicast_mac(std::uint32_t group) {
    return {0x01, 0x00, 0x5e,
            static_cast<std::uint8_t>(group >> 16 & 0x7f),  // 23 bits are kept, not 24
            static_cast<std::uint8_t>(group >> 8), static_cast<std::uint8_t>(group)};
}

inline std::vector<std::uint32_t> groups_with_same_mac(std::uint32_t group) {
    std::vector<std::uint32_t> out;
    for (std::uint32_t lost = 0; lost < 32; ++lost)
        out.push_back(0b1110u << 28 | lost << 23 | (group & 0x7fffff));
    return out;
}
