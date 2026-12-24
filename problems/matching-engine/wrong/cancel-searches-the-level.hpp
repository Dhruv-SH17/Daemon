#pragma once
#include <algorithm>
#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

enum class Side { buy, sell };
enum class OrderType { limit, market, ioc, fok };

struct NewOrder {
    std::uint64_t id;
    Side side;
    OrderType type;
    std::int64_t price;  // ignored for market orders
    std::uint32_t qty;
};

enum class EventType { accepted, rejected, trade, rested, cancelled };

// Fields that an event doesn't use stay 0.
struct Event {
    EventType type;
    std::uint64_t id;
    std::uint64_t resting_id = 0;
    std::int64_t price = 0;
    std::uint32_t qty = 0;
};

class MatchingEngine {
public:
    MatchingEngine() = default;
    MatchingEngine(const MatchingEngine&) = delete;  // index_ holds iterators into the levels
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    void submit(const NewOrder& order, std::vector<Event>& out) {
        if (order.qty == 0 || index_.contains(order.id)) {
            out.push_back({.type = EventType::rejected, .id = order.id});
            return;
        }
        out.push_back({.type = EventType::accepted, .id = order.id, .qty = order.qty});

        std::uint32_t left = order.qty;
        if (order.type != OrderType::fok || can_fill(order)) left = match(order, out);
        if (left == 0) return;

        if (order.type == OrderType::limit) {
            rest(order, left);
            out.push_back({.type = EventType::rested, .id = order.id, .price = order.price, .qty = left});
        } else {
            out.push_back({.type = EventType::cancelled, .id = order.id, .qty = left});
        }
    }

    void cancel(std::uint64_t id, std::vector<Event>& out) {
        const auto found = index_.find(id);
        if (found == index_.end()) {
            out.push_back({.type = EventType::rejected, .id = id});
            return;
        }
        const auto [side, level, order] = found->second;
        out.push_back({.type = EventType::cancelled, .id = id, .qty = order->qty});
        level->second.qty -= order->qty;
        for (auto it = level->second.orders.begin(); it != level->second.orders.end(); ++it) {
            if (it->id == id) {
                level->second.orders.erase(it);
                break;
            }
        }
        if (level->second.orders.empty()) levels(side).erase(level);
        index_.erase(found);
    }

    std::optional<std::int64_t> best(Side side) const {
        const Levels& book = levels(side);
        if (book.empty()) return std::nullopt;
        return price_of(side, book.begin()->first);
    }

    std::uint64_t qty_at(Side side, std::int64_t price) const {
        const Levels& book = levels(side);
        const auto it = book.find(key_of(side, price));
        return it == book.end() ? 0 : it->second.qty;
    }

private:
    struct Resting {
        std::uint64_t id;
        std::uint32_t qty;
    };
    struct Level {
        std::uint64_t qty = 0;  // total of orders
        std::list<Resting> orders;
    };
    using Levels = std::map<std::int64_t, Level>;  // best price first
    struct Position {
        Side side;
        Levels::iterator level;
        std::list<Resting>::iterator order;
    };

    // ~price reverses the order without overflowing, and undoes itself. Both sides then sort best first.
    static std::int64_t key_of(Side side, std::int64_t price) { return side == Side::buy ? ~price : price; }
    static std::int64_t price_of(Side side, std::int64_t key) { return key_of(side, key); }
    static Side opposite(Side side) { return side == Side::buy ? Side::sell : Side::buy; }

    static bool crosses(const NewOrder& order, std::int64_t resting_price) {
        if (order.type == OrderType::market) return true;
        return order.side == Side::buy ? resting_price <= order.price : resting_price >= order.price;
    }

    Levels& levels(Side side) { return side == Side::buy ? bids_ : asks_; }
    const Levels& levels(Side side) const { return side == Side::buy ? bids_ : asks_; }

    bool can_fill(const NewOrder& order) const {
        const Side other = opposite(order.side);
        std::uint64_t available = 0;
        for (const auto& [key, level] : levels(other)) {
            if (!crosses(order, price_of(other, key))) break;
            available += level.qty;
            if (available >= order.qty) return true;
        }
        return false;
    }

    // Trades as much as possible, and returns the quantity left over.
    std::uint32_t match(const NewOrder& order, std::vector<Event>& out) {
        const Side other = opposite(order.side);
        Levels& book = levels(other);
        std::uint32_t left = order.qty;
        while (left > 0 && !book.empty()) {
            const auto best = book.begin();
            const std::int64_t price = price_of(other, best->first);
            if (!crosses(order, price)) break;

            Level& level = best->second;
            while (left > 0 && !level.orders.empty()) {
                Resting& resting = level.orders.front();
                const std::uint32_t traded = std::min(left, resting.qty);
                out.push_back({EventType::trade, order.id, resting.id, price, traded});
                left -= traded;
                resting.qty -= traded;
                level.qty -= traded;
                if (resting.qty == 0) {
                    index_.erase(resting.id);
                    level.orders.pop_front();
                }
            }
            if (level.orders.empty()) book.erase(best);
        }
        return left;
    }

    void rest(const NewOrder& order, std::uint32_t qty) {
        const auto level = levels(order.side).try_emplace(key_of(order.side, order.price)).first;
        level->second.qty += qty;
        const auto position = level->second.orders.insert(level->second.orders.end(), {order.id, qty});
        index_.insert({order.id, {order.side, level, position}});
    }

    Levels bids_, asks_;
    std::unordered_map<std::uint64_t, Position> index_;  // every resting order
};
