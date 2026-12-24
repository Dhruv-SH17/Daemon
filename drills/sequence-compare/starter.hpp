#pragma once
#include <cstdint>

inline bool seq_before(std::uint32_t a, std::uint32_t b) {
    return a < b;  // TODO: wrong when the numbers wrap
}

inline bool in_window(std::uint32_t seq, std::uint32_t start, std::uint32_t size) {
    return seq >= start && seq < start + size;  // TODO: wrong when the window wraps
}

inline std::uint64_t unwrap(std::uint32_t seq, std::uint64_t reference) {
    (void)seq;  // TODO
    return reference;
}
