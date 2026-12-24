#pragma once
#include <cstdint>
#include <string_view>

enum class ParseStatus { Ok, Invalid, TooPrecise, Overflow };

struct ParsedPrice {
    ParseStatus status;
    std::int64_t ticks;  // 0 unless status is Ok
};

// Parses a decimal price into units of 10^-decimals.
constexpr ParsedPrice parse_price(std::string_view text, int decimals) noexcept {
    // TODO
    (void)text;
    (void)decimals;
    return {ParseStatus::Invalid, 0};
}
