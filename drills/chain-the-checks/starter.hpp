#pragma once
#include <expected>
#include <string>
#include <string_view>

struct Order {
    std::string symbol;
    int quantity;
};
enum class Reject { malformed, too_large, venue_busy, venue_closed };

std::expected<std::string, Reject> submit(std::string_view text, auto&& parse, auto&& check, auto&& send) {
    (void)text, (void)parse, (void)check, (void)send;
    return "";  // TODO
}
