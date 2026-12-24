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

namespace detail {
inline std::uint8_t u8(std::span<const std::byte> s, std::size_t at) { return std::to_integer<std::uint8_t>(s[at]); }
inline std::uint16_t be16(std::span<const std::byte> s, std::size_t at) {
    return static_cast<std::uint16_t>(u8(s, at) << 8 | u8(s, at + 1));
}
inline std::uint32_t be32(std::span<const std::byte> s, std::size_t at) {
    return std::uint32_t{be16(s, at)} << 16 | be16(s, at + 2);
}

inline bool parse_options(std::span<const std::byte> options, TcpSegment& out) {
    while (!options.empty()) {
        const auto kind = u8(options, 0);
        if (kind == 0) return true;
        if (kind == 1) {
            options = options.subspan(1);
            continue;
        }
        if (options.size() < 2) return false;
        const std::size_t length = u8(options, 1);
        if (length < 2 || length > options.size()) return false;  // below 2 would never advance
        if (kind == 2) {
            if (length != 4) return false;
            out.mss = be16(options, 2);
        } else if (kind == 3) {
            if (length != 3) return false;
            out.window_scale = u8(options, 2);
        }
        options = options.subspan(length);
    }
    return true;
}
}  // namespace detail

inline std::optional<TcpSegment> parse_tcp(std::span<const std::byte> segment) {
    using namespace detail;
    if (segment.size() < 20) return std::nullopt;
    const std::size_t header = static_cast<std::size_t>(u8(segment, 12) >> 4) * 4;
    if (header < 20 || header > segment.size()) return std::nullopt;

    TcpSegment out;
    out.source_port = be16(segment, 0);
    out.destination_port = be16(segment, 2);
    out.seq = be32(segment, 4);
    out.ack = be32(segment, 8);
    const auto flags = u8(segment, 13);
    out.fin = flags & 0x01;
    out.syn = flags & 0x02;
    out.rst = flags & 0x04;
    out.psh = flags & 0x08;
    out.has_ack = flags & 0x10;
    out.window = be16(segment, 14);
    if (!parse_options(segment.subspan(20, header - 20), out)) return std::nullopt;
    out.payload = segment.subspan(header);
    return out;
}
