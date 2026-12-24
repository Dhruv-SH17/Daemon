#pragma once
#include <cstddef>
#include <cstdint>
#include <immintrin.h>
#include <optional>
#include <span>
#include <string_view>

struct FixField {
    std::uint32_t tag;        // the number before '='
    std::uint32_t value_pos;  // offset of the value's first byte in the message
    std::uint32_t value_len;  // length of the value, without the SOH
};

// Fills `out` with the fields of `msg`, in order, and returns how many there are.
// Returns nullopt if the message is malformed or has more fields than `out` can hold.
inline std::optional<std::size_t> index_fields(std::string_view msg, std::span<FixField> out) {
    // TODO
    (void)msg;
    (void)out;
    return std::nullopt;
}
