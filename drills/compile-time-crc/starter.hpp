#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

constexpr std::array<std::uint32_t, 256> make_crc_table() {
    std::array<std::uint32_t, 256> table{};
    // TODO
    return table;
}

inline constexpr std::array<std::uint32_t, 256> kCrcTable = make_crc_table();

constexpr std::uint32_t crc32(std::string_view data) {
    (void)data;  // TODO
    return 0;
}
