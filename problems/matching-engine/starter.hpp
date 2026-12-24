#pragma once
#include <cstdint>
#include <optional>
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
    // Appends the order's events to out.
    void submit(const NewOrder& order, std::vector<Event>& out) {
        // TODO
        (void)order;
        (void)out;
    }

    // Emits cancelled, or rejected if the order isn't resting.
    void cancel(std::uint64_t id, std::vector<Event>& out) {
        // TODO
        (void)id;
        (void)out;
    }

    // Highest resting buy price, or lowest resting sell price.
    std::optional<std::int64_t> best(Side side) const {
        // TODO
        (void)side;
        return std::nullopt;
    }

    // Total quantity resting at a price.
    std::uint64_t qty_at(Side side, std::int64_t price) const {
        // TODO
        (void)side;
        (void)price;
        return 0;
    }
};
