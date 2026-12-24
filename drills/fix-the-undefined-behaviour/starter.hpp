#pragma once
#include <cstdint>
#include <cstdlib>

// Each of these has a bug at the edges. Press Run and read what the sanitizer says.
inline std::int64_t notional(std::int32_t price, std::int32_t quantity) {
    return price * quantity;
}

inline std::uint32_t distance(std::int32_t a, std::int32_t b) {
    return static_cast<std::uint32_t>(std::abs(a - b));
}

inline bool exceeds(std::int32_t position, std::int32_t quantity, std::int32_t limit) {
    return position + quantity > limit;
}

inline std::uint64_t low_mask(int bits) {
    return static_cast<std::uint64_t>((1 << bits) - 1);
}

inline std::uint32_t load_u32(const unsigned char* p) {
    return *reinterpret_cast<const std::uint32_t*>(p);
}
