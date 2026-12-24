#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

inline long last_index_of(const std::vector<int>& v, int x) {
    for (std::size_t i = v.size(); i-- > 0;)  // tests, then steps down
        if (v[i] == x) return static_cast<long>(i);
    return -1;
}

inline std::string_view longest_name(const std::vector<std::string>& names) {
    std::string_view best;
    for (const std::string& name : names)  // a reference, not a copy
        if (name.size() > best.size()) best = name;
    return best;
}

inline std::uint32_t checksum(std::string_view text) {
    std::uint32_t h = 7;  // unsigned arithmetic wraps by definition
    for (char c : text) h = h * 31 + static_cast<unsigned char>(c);
    return h;
}

inline std::uint32_t rotate_left(std::uint32_t x, unsigned n) {
    return (x << n) | (x >> (-n & 31));  // a shift by 32 would be undefined
}
