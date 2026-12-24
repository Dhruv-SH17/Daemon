#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

struct Level { std::int64_t price; std::uint64_t qty; };

inline std::uint32_t crc32(std::string_view data) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (char c : data) {
        crc ^= static_cast<unsigned char>(c);
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320u : 0u);
    }
    return crc ^ 0xFFFFFFFFu;
}

inline std::uint32_t book_checksum(std::span<const Level> bids, std::span<const Level> asks) {
    std::string text;
    const auto append = [&](std::span<const Level> side, std::size_t i) {
        if (i >= side.size()) return;
        if (!text.empty()) text += ':';
        text += std::to_string(side[i].price) + ':' + std::to_string(side[i].qty);
    };
    for (std::size_t i = 0; i < std::min<std::size_t>(10, std::min(bids.size(), asks.size())); ++i) {
        append(bids, i);
        append(asks, i);
    }
    return crc32(text);
}
