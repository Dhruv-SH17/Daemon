#pragma once
#include <charconv>
#include <expected>
#include <string_view>
#include <system_error>

enum class ParseError { empty, not_a_number, out_of_range };

inline std::expected<int, ParseError> parse_quantity(std::string_view text) noexcept {
    if (text.empty()) return std::unexpected(ParseError::empty);
    int value = 0;
    const char* last = text.data() + text.size();
    auto [end, error] = std::from_chars(text.data(), last, value);
    if (error == std::errc::invalid_argument) return std::unexpected(ParseError::not_a_number);
    if (error == std::errc::result_out_of_range || value < 1 || value > 1'000'000) return std::unexpected(ParseError::out_of_range);
    return value;
}
