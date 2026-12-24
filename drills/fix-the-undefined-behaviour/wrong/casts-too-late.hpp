#pragma once
#include <cstdint>
#include <cstring>

inline std::int64_t notional(std::int32_t price, std::int32_t quantity) {
    return static_cast<std::int64_t>(price * quantity);
}

inline std::uint32_t distance(std::int32_t a, std::int32_t b) {
    const std::int64_t d = std::int64_t{a} - b;
    return static_cast<std::uint32_t>(d < 0 ? -d : d);
}

inline bool exceeds(std::int32_t position, std::int32_t quantity, std::int32_t limit) {
    return std::int64_t{position} + quantity > limit;
}

inline std::uint64_t low_mask(int bits) {
    if (bits == 64) return ~std::uint64_t{0};
    return (std::uint64_t{1} << bits) - 1;
}

inline std::uint32_t load_u32(const unsigned char* p) {
    std::uint32_t v;
    std::memcpy(&v, p, sizeof v);
    return v;
}
