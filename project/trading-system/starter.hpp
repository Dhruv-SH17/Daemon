#pragma once
#include "feed_handler.hpp"
#include "order_books.hpp"
#include "order_manager.hpp"
#include "strategy.hpp"
#include "types.hpp"
#include <span>
#include <variant>
#include <vector>

template <class Gateway>
class TradingSystem {
public:
    static constexpr std::uint64_t kGapTimeout = 1'000'000;  // nanoseconds

    TradingSystem(Gateway& gateway, std::size_t instruments, QuoteParams params, Limits limits)
        : books_(instruments), strategy_(instruments, params), orders_(gateway, instruments, limits) {}
    TradingSystem(const TradingSystem&) = delete;
    TradingSystem& operator=(const TradingSystem&) = delete;

    void on_packet(std::span<const std::byte> packet, std::uint64_t now) {
        // TODO
        (void)packet, (void)now;
    }

    // Called often, whether or not there are packets.
    void on_timer(std::uint64_t now) {
        // TODO
        (void)now;
    }

    void on_order_event(const OrderEvent& event, std::uint64_t now) {
        // TODO
        (void)event, (void)now;
    }

    void halt() {
        // TODO
    }

    const Books& books() const { return books_; }
    const Strategy& strategy() const { return strategy_; }
    const OrderManager<Gateway>& orders() const { return orders_; }
    const FeedStats& feed_stats() const { return stats_; }  // TODO: from the feed handler

private:
    // TODO: add a feed handler, and the handler that it calls. Rearrange these as you like.
    Books books_;
    Strategy strategy_;
    OrderManager<Gateway> orders_;
    FeedStats stats_;
};
