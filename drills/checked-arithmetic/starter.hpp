#pragma once
#include <cstdint>
#include <limits>
#include <optional>

// TODO: checking after the overflow is too late.
inline std::optional<std::int64_t> checked_add(std::int64_t a, std::int64_t b) {
    const std::int64_t sum = a + b;
    if (b > 0 && sum < a) return std::nullopt;
    return sum;
}

inline std::optional<std::int64_t> checked_mul(std::int64_t a, std::int64_t b) {
    const std::int64_t product = a * b;
    if (b != 0 && product / b != a) return std::nullopt;
    return product;
}
