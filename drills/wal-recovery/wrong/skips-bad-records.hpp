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

namespace detail {
inline void put_u32(std::string& out, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out += static_cast<char>(v >> (8 * i) & 0xFF);
}
inline std::uint32_t get_u32(std::string_view in) {
    std::uint32_t v = 0;
    for (std::size_t i = 0; i < 4; ++i) v |= std::uint32_t{static_cast<unsigned char>(in[i])} << (8 * i);
    return v;
}
inline std::uint32_t record_checksum(std::string_view length, std::string_view payload) {
    return checksum(std::string(length) += payload);
}
}  // namespace detail

inline void append_record(std::string& log, std::string_view payload) {
    std::string length;
    detail::put_u32(length, static_cast<std::uint32_t>(payload.size()));
    log += length;
    detail::put_u32(log, detail::record_checksum(length, payload));
    log += payload;
}

inline Recovered recover(std::string_view log) {
    constexpr std::size_t kHeader = 8;
    Recovered r;
    while (log.size() - r.valid_bytes >= kHeader) {
        const std::string_view rest = log.substr(r.valid_bytes);
        const std::size_t length = detail::get_u32(rest);
        if (length > rest.size() - kHeader) break;  // cut short, or a damaged length
        const std::string_view payload = rest.substr(kHeader, length);
        if (detail::get_u32(rest.substr(4)) != detail::record_checksum(rest.substr(0, 4), payload)) {
            r.valid_bytes += kHeader + length;
            continue;
        }
        r.records.emplace_back(payload);
        r.valid_bytes += kHeader + length;
    }
    return r;
}
