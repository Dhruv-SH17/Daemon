#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

enum class ParseStatus { Ok, Invalid, TooPrecise, Overflow };

struct ParsedPrice {
    ParseStatus status;
    std::int64_t ticks;  // 0 unless status is Ok
};

constexpr bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }

constexpr ParsedPrice parse_price(std::string_view text, int decimals) noexcept {
    const std::size_t n = text.size();
    std::size_t i = 0;
    const bool negative = n > 0 && text[0] == '-';
    if (negative) ++i;

    // Accumulate the negated value, because the lowest int64_t has no positive counterpart.
    std::int64_t value = 0;
    bool overflow = false, inexact = false;
    auto append = [&](int digit) {
        overflow |= __builtin_mul_overflow(value, 10, &value);
        overflow |= __builtin_sub_overflow(value, digit, &value);
    };

    const std::size_t whole = i;
    for (; i < n && is_digit(text[i]); ++i) append(text[i] - '0');
    if (i == whole) return {ParseStatus::Invalid, 0};

    int places = 0;
    if (i < n) {
        if (text[i++] != '.' || i == n) return {ParseStatus::Invalid, 0};
        for (; i < n; ++i) {
            if (!is_digit(text[i])) return {ParseStatus::Invalid, 0};
            if (places < decimals) {
                append(text[i] - '0');
                ++places;
            } else if (text[i] != '0') {
                inexact = true;  // keep going: a later character may still make the text invalid
            }
        }
    }
    for (; places < decimals; ++places) append(0);

    if (inexact) return {ParseStatus::TooPrecise, 0};
    std::int64_t positive = 0;
    overflow |= __builtin_sub_overflow(std::int64_t{0}, value, &positive);
    if (!negative) value = positive;
    if (overflow) return {ParseStatus::Overflow, 0};
    return {ParseStatus::Ok, value};
}
