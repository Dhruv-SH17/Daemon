#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

struct Level { std::int64_t price; std::uint64_t qty; };

inline std::uint32_t crc32(std::string_view data) {
    (void)data;  // TODO
    return 0;
}

inline std::uint32_t book_checksum(std::span<const Level> bids, std::span<const Level> asks) {
    (void)bids; (void)asks;  // TODO
    return 0;
}
