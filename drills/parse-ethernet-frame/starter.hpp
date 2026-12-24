#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct EthernetFrame {
    std::array<std::uint8_t, 6> destination{};
    std::array<std::uint8_t, 6> source{};
    std::optional<std::uint16_t> vlan;
    std::uint16_t type = 0;
    std::span<const std::byte> payload;
};

inline std::optional<EthernetFrame> parse_ethernet(std::span<const std::byte> frame) {
    (void)frame;  // TODO
    return std::nullopt;
}
