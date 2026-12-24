#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

namespace detail {
inline std::uint16_t folded_sum(std::span<const std::byte> data) {
    std::uint32_t sum = 0;  // 64 bits, so that a long block can't overflow it
    std::size_t i = 0;
    for (; i + 1 < data.size(); i += 2)
        sum += std::to_integer<std::uint32_t>(data[i]) << 8 | std::to_integer<std::uint32_t>(data[i + 1]);
    if (i < data.size()) sum += std::to_integer<std::uint32_t>(data[i]) << 8;  // the missing byte is zero
    while (sum >> 16) sum = (sum & 0xffff) + (sum >> 16);
    return static_cast<std::uint16_t>(sum);
}
}  // namespace detail

inline std::uint16_t internet_checksum(std::span<const std::byte> data) {
    return static_cast<std::uint16_t>(~detail::folded_sum(data));
}

inline bool checksum_ok(std::span<const std::byte> data) {
    return detail::folded_sum(data) == 0xffff;  // sum + ~sum is all ones
}
