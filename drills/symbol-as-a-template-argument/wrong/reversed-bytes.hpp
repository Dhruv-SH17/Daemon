#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

constexpr std::uint64_t pack(std::string_view s) {
    std::uint64_t out = 0;
    for (std::size_t i = 0; i < 8; ++i) {
        const char c = i < s.size() ? s[i] : ' ';
        out |= std::uint64_t{static_cast<unsigned char>(c)} << (8 * i);
    }
    return out;
}

template <std::size_t N>
struct FixedString {
    char text[N]{};  // public, so the type can be a template parameter

    consteval FixedString(const char (&literal)[N]) {
        for (std::size_t i = 0; i < N; ++i) text[i] = literal[i];
    }

    static constexpr std::size_t size() { return N - 1; }  // without the final zero
    constexpr std::string_view view() const { return {text, size()}; }
};

template <FixedString S>
    requires(S.size() >= 1 && S.size() <= 8)
consteval std::uint64_t symbol() {
    return pack(S.view());
}
