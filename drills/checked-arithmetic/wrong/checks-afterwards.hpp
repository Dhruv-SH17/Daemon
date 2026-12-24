#pragma once
#include <cstdint>
#include <limits>
#include <optional>

inline std::optional<std::int64_t> checked_add(std::int64_t a, std::int64_t b) {
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    const std::int64_t sum = a + b;
    if ((b > 0 && sum < a) || (b < 0 && sum > a)) return std::nullopt;
    (void)max, (void)min;
    return sum;
}

inline std::optional<std::int64_t> checked_mul(std::int64_t a, std::int64_t b) {
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    if (a == 0 || b == 0) return 0;
    bool overflows;
    if (a > 0) overflows = b > 0 ? a > max / b : b < min / a;  // never divides min by -1
    else overflows = b > 0 ? a < min / b : b < max / a;        // both negative: the result is positive
    if (overflows) return std::nullopt;
    return a * b;
}
