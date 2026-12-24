#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

constexpr std::uint64_t pack(std::string_view s) {
    (void)s;  // TODO
    return 0;
}

template <std::size_t N>
struct FixedString {
    consteval FixedString(const char (&literal)[N]) {
        (void)literal;  // TODO: keep a copy of the characters
    }
};

template <FixedString S>  // TODO: constrain the length
consteval std::uint64_t symbol() {
    return 0;  // TODO
}
