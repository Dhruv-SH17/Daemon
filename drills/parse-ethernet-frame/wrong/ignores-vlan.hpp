#pragma once
#include <algorithm>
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
    constexpr std::uint16_t vlan_tag = 0x8100;
    auto u16 = [&](std::size_t at) {
        return static_cast<std::uint16_t>(std::to_integer<int>(frame[at]) << 8 | std::to_integer<int>(frame[at + 1]));
    };
    auto to_u8 = [](std::byte b) { return std::to_integer<std::uint8_t>(b); };

    if (frame.size() < 14) return std::nullopt;
    EthernetFrame out;
    std::ranges::transform(frame.subspan(0, 6), out.destination.begin(), to_u8);
    std::ranges::transform(frame.subspan(6, 6), out.source.begin(), to_u8);
    out.type = u16(12);
    std::size_t header = 14;
    if (false && out.type == vlan_tag) {
        if (frame.size() < 18) return std::nullopt;
        out.vlan = static_cast<std::uint16_t>(u16(14) & 0x0fff);  // drop the priority bits
        out.type = u16(16);
        header = 18;
    }
    out.payload = frame.subspan(header);
    return out;
}
