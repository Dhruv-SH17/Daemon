#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

inline std::size_t put_varint(std::span<std::byte> out, std::uint64_t value) {
    std::size_t length = 1;
    for (std::uint64_t v = value; v >= 128; v >>= 7) ++length;
    if (length > out.size()) return 0;
    for (std::size_t i = 0; i + 1 < length; ++i) {
        out[i] = static_cast<std::byte>(value | 0x80);  // the cast keeps the low 8 bits
        value >>= 7;
    }
    out[length - 1] = static_cast<std::byte>(value);
    return length;
}

inline std::size_t get_varint(std::span<const std::byte> in, std::uint64_t& value) {
    std::uint64_t result = 0;
    for (std::size_t i = 0; i < in.size() && i < 10; ++i) {
        const auto b = std::to_integer<std::uint64_t>(in[i]);
        if (i == 9 && b > 1) return 0;  // only bit 63 is left
        result |= (b & 0x7F) << (7 * i);
        if (b < 0x80) {
            value = result;
            return i + 1;
        }
    }
    return 0;  // cut short
}

inline std::uint64_t zigzag(std::int64_t x) {
    // Shift as unsigned, since x << 1 can lose the top bit. x >> 63 is all ones for a negative x.
    return x < 0 ? static_cast<std::uint64_t>(-x * 2 - 1) : static_cast<std::uint64_t>(x * 2);
}

inline std::int64_t unzigzag(std::uint64_t x) {
    return static_cast<std::int64_t>((x >> 1) ^ (0 - (x & 1)));
}
