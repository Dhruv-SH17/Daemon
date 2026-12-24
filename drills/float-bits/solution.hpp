#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

template <class T>
T load(const std::byte* p) {
    static_assert(std::is_trivially_copyable_v<T>);
    T out;
    std::memcpy(&out, p, sizeof out);
    return out;
}

inline std::int64_t order_key(double x) {
    const auto bits = std::bit_cast<std::int64_t>(x);
    // Negative doubles have the top bit set, and a larger magnitude gives larger bits. Flip their order.
    return bits < 0 ? std::numeric_limits<std::int64_t>::min() - bits : bits;
}

inline std::uint64_t ulp_distance(double a, double b) {
    const std::int64_t ka = order_key(a), kb = order_key(b);
    // Unsigned subtraction is exact here, even when the signed difference would overflow.
    return ka > kb ? static_cast<std::uint64_t>(ka) - static_cast<std::uint64_t>(kb)
                   : static_cast<std::uint64_t>(kb) - static_cast<std::uint64_t>(ka);
}
