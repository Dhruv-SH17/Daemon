#pragma once
#include <cstdint>
#include <span>

inline std::uint32_t rss_hash(std::span<const std::uint8_t, 40> key, std::uint32_t source_ip,
                              std::uint32_t destination_ip, std::uint16_t source_port,
                              std::uint16_t destination_port) {
    (void)key, (void)source_ip, (void)destination_ip, (void)source_port, (void)destination_port;  // TODO
    return 0;
}

inline std::uint16_t rss_queue(std::uint32_t hash, std::span<const std::uint16_t> table) {
    (void)hash, (void)table;  // TODO
    return 0;
}
