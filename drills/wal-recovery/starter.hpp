#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// FNV-1a.
inline std::uint32_t checksum(std::string_view bytes) {
    std::uint32_t h = 2166136261u;
    for (const char c : bytes) h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
    return h;
}

struct Recovered {
    std::vector<std::string> records;
    std::size_t valid_bytes = 0;
};

inline void append_record(std::string& log, std::string_view payload) {
    (void)log, (void)payload;  // TODO
}

inline Recovered recover(std::string_view log) {
    (void)log;  // TODO
    return {};
}
