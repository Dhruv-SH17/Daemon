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

inline std::optional<Datagram> parse_ipv4_udp(std::span<const std::byte> packet) {
    (void)packet;  // TODO
    return std::nullopt;
}
