#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct Datagram {
    std::uint32_t source_ip = 0, destination_ip = 0;
    std::uint16_t source_port = 0, destination_port = 0;
    std::span<const std::byte> payload;
};

namespace detail {
inline std::uint16_t be16(std::span<const std::byte> s, std::size_t at) {
    return static_cast<std::uint16_t>(std::to_integer<int>(s[at]) << 8 | std::to_integer<int>(s[at + 1]));
}
inline std::uint32_t be32(std::span<const std::byte> s, std::size_t at) {
    return std::uint32_t{be16(s, at)} << 16 | be16(s, at + 2);
}
}  // namespace detail

inline std::optional<Datagram> parse_ipv4_udp(std::span<const std::byte> packet) {
    using detail::be16, detail::be32;
    if (packet.size() < 20) return std::nullopt;
    const auto first = std::to_integer<unsigned>(packet[0]);
    const std::size_t header = (first & 0xf) * 4;
    if (first >> 4 != 4 || header < 20) return std::nullopt;

    const std::size_t total = be16(packet, 2);
    if (total < header || total > packet.size()) return std::nullopt;
    if (be16(packet, 6) & 0x3fff) return std::nullopt;  // more fragments, or an offset
    if (std::to_integer<int>(packet[9]) != 17) return std::nullopt;

    const auto udp = packet.first(total).subspan(header);  // padding is gone from here on
    if (udp.size() < 8) return std::nullopt;
    const std::size_t length = be16(udp, 4);
    if (length < 8 || header + length > packet.size()) return std::nullopt;

    return Datagram{be32(packet, 12), be32(packet, 16), be16(udp, 0), be16(udp, 2), udp.subspan(8, length - 8)};
}
