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
    auto send_with_retry = [&](const Order& order) {
        return send(order).or_else([&](Reject why) -> std::expected<long, Reject> {
            if (why == Reject::venue_busy) return send(order);
            return std::unexpected(why);
        });
    };
    return parse(text)
        .and_then([&](const Order& order) {
            return check(order).and_then([&] { return send_with_retry(order); });
        })
        .transform([](long id) { return "ACK " + std::to_string(id); });
}
