#pragma once
#include <charconv>
#include <expected>
#include <string_view>

enum class ParseError { empty, not_a_number, out_of_range };

inline std::expected<int, ParseError> parse_quantity(std::string_view text) noexcept {
    (void)text;
    return 0;  // TODO
}
