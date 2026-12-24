#pragma once
#include <array>
#include <cstdint>
#include <vector>

inline bool is_multicast(std::uint32_t ip) {
    (void)ip;  // TODO
    return false;
}

inline std::array<std::uint8_t, 6> multicast_mac(std::uint32_t group) {
    (void)group;  // TODO
    return {};
}

inline std::vector<std::uint32_t> groups_with_same_mac(std::uint32_t group) {
    (void)group;  // TODO
    return {};
}
