#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

struct FixField {
    std::uint32_t tag;        // the number before '='
    std::uint32_t value_pos;  // offset of the value's first byte in the message
    std::uint32_t value_len;  // length of the value, without the SOH
};

// BUG: correct, but no faster than the baseline.
inline std::optional<std::size_t> index_fields(std::string_view msg, std::span<FixField> out) {
    std::size_t count = 0, i = 0;
    while (i < msg.size()) {
        const std::size_t start = i;
        std::uint32_t tag = 0;
        while (i < msg.size() && msg[i] != '=') {
            const auto d = static_cast<unsigned>(msg[i] - '0');
            if (d > 9 || (i == start && d == 0) || i - start == 9) return std::nullopt;
            tag = tag * 10 + d;
            ++i;
        }
        if (i == msg.size() || i == start) return std::nullopt;
        const std::size_t value = ++i;
        while (i < msg.size() && msg[i] != '\x01') ++i;
        if (i == msg.size() || i == value || count == out.size()) return std::nullopt;
        out[count++] = {tag, static_cast<std::uint32_t>(value), static_cast<std::uint32_t>(i - value)};
        ++i;
    }
    return count;
}
