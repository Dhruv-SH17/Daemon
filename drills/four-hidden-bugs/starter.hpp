#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// TODO: each function has one bug.

inline long last_index_of(const std::vector<int>& v, int x) {
    for (std::size_t i = v.size() - 1; static_cast<long>(i) >= -1; --i)
        if (v[i] == x) return static_cast<long>(i);
    return -1;
}

inline std::string_view longest_name(const std::vector<std::string>& names) {
    std::string_view best;
    for (auto name : names)
        if (name.size() > best.size()) best = name;
    return best;
}

inline std::uint32_t checksum(std::string_view text) {
    int h = 7;
    for (char c : text) h = h * 31 + static_cast<unsigned char>(c);
    return static_cast<std::uint32_t>(h);
}

inline std::uint32_t rotate_left(std::uint32_t x, unsigned n) {
    return (x << n) | (x >> (32 - n));
}
