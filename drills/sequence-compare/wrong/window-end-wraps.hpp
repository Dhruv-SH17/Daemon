#pragma once
#include <cstdint>

inline bool seq_before(std::uint32_t a, std::uint32_t b) {
    return static_cast<std::int32_t>(a - b) < 0;  // the subtraction wraps, then the sign says which side
}

inline bool in_window(std::uint32_t seq, std::uint32_t start, std::uint32_t size) {
    return seq >= start && seq < start + size;  // anything before start wraps to a huge distance
}

inline std::uint64_t unwrap(std::uint32_t seq, std::uint64_t reference) {
    const auto distance = static_cast<std::int32_t>(seq - static_cast<std::uint32_t>(reference));
    return reference + static_cast<std::uint64_t>(std::int64_t{distance});
}
