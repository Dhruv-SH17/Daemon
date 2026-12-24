// Wrong: quotes after each message, from books that are only half updated.
#pragma once
#include "feed_handler.hpp"
#include "order_books.hpp"
#include "order_manager.hpp"
#include "strategy.hpp"
#include "types.hpp"
#include <functional>
#include <optional>
#include <span>
#include <variant>
#include <vector>

template <class Gateway>
class TradingSystem {
public:
    static constexpr std::uint64_t kGapTimeout = 1'000'000;  // nanoseconds

    TradingSystem(Gateway& gateway, std::size_t instruments, QuoteParams params, Limits limits)
        : market_(instruments), feed_(market_), strategy_(instruments, params), orders_(gateway, instruments, limits) {}
    TradingSystem(const TradingSystem&) = delete;  // the feed handler holds a reference to market_
    TradingSystem& operator=(const TradingSystem&) = delete;

    void on_packet(std::span<const std::byte> packet, std::uint64_t now) {
        market_.changed_now = [this, now] { requote(now); };
        feed_.on_packet(packet);
        if (!feed_.waiting()) missing_ = 0;
        else if (missing_ != feed_.next_seq()) missing_ = feed_.next_seq(), since_ = now;
        on_timer(now);
    }

    void on_timer(std::uint64_t now) {
        if (missing_ != 0 && now - since_ >= kGapTimeout) {
            market_.changed_now = [this, now] { requote(now); };
            feed_.give_up();
            missing_ = feed_.waiting() ? feed_.next_seq() : 0;
            since_ = now;
        }
        requote(now);
    }

    void on_order_event(const OrderEvent& event, std::uint64_t now) {
        if (const auto* filled = std::get_if<Filled>(&event)) {
            if (const std::optional<Fill> f = orders_.on(*filled, now)) {
                strategy_.on_fill(f->instrument, f->side, f->price, f->qty);
                market_.touch(f->instrument);
            }
        } else if (const auto* rejected = std::get_if<Rejected>(&event)) {
            orders_.on(*rejected, now);
        } else {
            orders_.on(std::get<Cancelled>(event), now);
        }
        requote(now);
    }

    void halt() { orders_.halt(); }

    const Books& books() const { return market_.books; }
    const Strategy& strategy() const { return strategy_; }
    const OrderManager<Gateway>& orders() const { return orders_; }
    const FeedStats& feed_stats() const { return feed_.stats(); }

private:
    // Applies market data to the books, and remembers which instruments need new quotes.
    struct Market {
        explicit Market(std::size_t instruments) : books(instruments), changed(instruments) { list.reserve(instruments); }

        template <class Message>
        void on(const Message& m) {
            if (books.on(m)) touch(m.instrument), changed_now();
        }
        void on_gap() {
            books.invalidate();
            for (std::size_t i = 0; i < changed.size(); ++i) touch(static_cast<Instrument>(i));
        }
        void touch(Instrument i) {
            if (!changed[i]) changed[i] = true, list.push_back(i);
        }

        std::function<void()> changed_now;
        Books books;
        std::vector<char> changed;
        std::vector<Instrument> list;
    };

    // Runs once all of a packet has been applied, so it never acts on a half-updated book.
    void requote(std::uint64_t now) {
        for (const Instrument i : market_.list) {
            market_.changed[i] = false;
            const Quotes q = strategy_.quote(i, market_.books.bbo(i), market_.books.valid(i));
            orders_.set_target(i, Side::buy, q.bid, now);
            orders_.set_target(i, Side::sell, q.ask, now);
        }
        market_.list.clear();
    }

    Market market_;
    FeedHandler<Market> feed_;
    Strategy strategy_;
    OrderManager<Gateway> orders_;
    std::uint64_t missing_ = 0;  // the packet we're waiting for, or 0
    std::uint64_t since_ = 0;
};
