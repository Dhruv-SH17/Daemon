#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct TcpSegment {
    std::uint16_t source_port = 0, destination_port = 0;
    std::uint32_t seq = 0, ack = 0;
    bool fin = false, syn = false, rst = false, psh = false, has_ack = false;
    std::uint16_t window = 0;
    std::optional<std::uint16_t> mss;
    std::optional<std::uint8_t> window_scale;
    std::span<const std::byte> payload;
};

inline std::optional<TcpSegment> parse_tcp(std::span<const std::byte> segment) {
    (void)segment;  // TODO
    return std::nullopt;
}
