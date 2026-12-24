#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

inline std::uint32_t rss_hash(std::span<const std::uint8_t, 40> key, std::uint32_t source_ip,
                              std::uint32_t destination_ip, std::uint16_t source_port,
                              std::uint16_t destination_port) {
    std::array<std::uint8_t, 12> input;
    std::size_t n = 0;
    auto put = [&](std::uint32_t value, int bytes) {
        for (int shift = (bytes - 1) * 8; shift >= 0; shift -= 8) input[n++] = static_cast<std::uint8_t>(value >> shift);
    };
    put(source_ip, 4);
    put(destination_ip, 4);
    put(source_port, 2);
    put(destination_port, 2);

    std::uint32_t window = std::uint32_t{key[0]} << 24 | std::uint32_t{key[1]} << 16 | std::uint32_t{key[2]} << 8 | key[3];
    std::size_t next_key_bit = 32;
    std::uint32_t hash = 0;
    for (std::uint8_t byte : input) {
        for (int bit = 7; bit >= 0; --bit) {
            if (byte >> bit & 1) hash ^= window;
            const std::uint32_t incoming = key[next_key_bit / 8] >> (7 - next_key_bit % 8) & 1;
            window = window << 1 | incoming;
            ++next_key_bit;
        }
    }
    return hash;
}

inline std::uint16_t rss_queue(std::uint32_t hash, std::span<const std::uint16_t> table) {
    return table[(hash >> 16) & (table.size() - 1)];
}
