#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <unordered_map>

enum class Side { buy, sell };

struct Level {
    std::int64_t price;
    std::uint64_t qty;     // total quantity at this price
    std::uint32_t orders;  // number of orders at this price
};

class OrderBook {
public:
    OrderBook() = default;
    OrderBook(const OrderBook&) = delete;  // orders and levels point at each other
    OrderBook& operator=(const OrderBook&) = delete;

    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty) {
        if (qty == 0) return false;
        const auto [it, inserted] = orders_.try_emplace(id);
        if (!inserted) return false;
        Order& o = it->second;
        o.id = id;
        o.side = side;
        o.qty = qty;
        push_back(o, price);
        return true;
    }

    bool cancel(std::uint64_t id) {
        const auto it = orders_.find(id);
        if (it == orders_.end()) return false;
        unlink(it->second);
        orders_.erase(it);
        return true;
    }

    bool reduce(std::uint64_t id, std::uint32_t by) {
        const auto it = orders_.find(id);
        if (it == orders_.end() || by == 0) return false;
        Order& o = it->second;
        if (by >= o.qty) {
            unlink(o);
            orders_.erase(it);
        } else {
            o.qty -= by;
            o.queue->total.qty -= by;
        }
        return true;
    }

    bool modify(std::uint64_t id, std::int64_t price, std::uint32_t qty) {
        const auto it = orders_.find(id);
        if (it == orders_.end() || qty == 0) return false;
        Order& o = it->second;
        if (price == o.queue->total.price && qty <= o.qty) {
            o.queue->total.qty -= o.qty - qty;
            o.qty = qty;
        } else {
            unlink(o);
            o.qty = qty;
            push_back(o, price);
        }
        return true;
    }

    std::optional<Level> best_bid() const { return best(Side::buy); }
    std::optional<Level> best_ask() const { return best(Side::sell); }

    std::size_t depth(Side side, std::span<Level> out) const {
        std::size_t n = 0;
        for (const auto& [key, queue] : queues(side)) {
            if (n == out.size()) break;
            out[n++] = queue.total;
        }
        return n;
    }

    std::optional<std::uint64_t> front(Side side) const {
        const Queues& q = queues(side);
        if (q.empty()) return std::nullopt;
        const Order* head = q.begin()->second.head;
        return head ? std::optional(head->id) : std::nullopt;
    }

    std::size_t size() const { return orders_.size(); }

private:
    struct Queue;
    struct Order {
        std::uint64_t id = 0;
        Order* prev = nullptr;
        Order* next = nullptr;
        Queue* queue = nullptr;
        std::uint32_t qty = 0;
        Side side = Side::buy;
    };
    struct Queue {
        Level total{};
        Order* head = nullptr;
        Order* tail = nullptr;
    };
    using Queues = std::map<std::int64_t, Queue>;  // best level first

    // ~price is -price - 1, so it reverses the order without overflowing. Both sides then sort best first.
    static std::int64_t key_of(Side side, std::int64_t price) { return side == Side::buy ? ~price : price; }

    Queues& queues(Side side) { return side == Side::buy ? bids_ : asks_; }
    const Queues& queues(Side side) const { return side == Side::buy ? bids_ : asks_; }

    std::optional<Level> best(Side side) const {
        const Queues& q = queues(side);
        if (q.empty()) return std::nullopt;
        return q.begin()->second.total;
    }

    void push_back(Order& o, std::int64_t price) {
        Queue& q = queues(o.side)[key_of(o.side, price)];
        q.total.price = price;
        q.total.qty += o.qty;
        ++q.total.orders;
        o.queue = &q;
        o.prev = q.tail;
        o.next = nullptr;
        (q.tail ? q.tail->next : q.head) = &o;
        q.tail = &o;
    }

    void unlink(Order& o) {
        Queue& q = *o.queue;
        (o.prev ? o.prev->next : q.head) = o.next;
        (o.next ? o.next->prev : q.tail) = o.prev;
        q.total.qty -= o.qty;
        --q.total.orders;
    }

    // Both containers keep their elements at fixed addresses, so the pointers above stay valid.
    std::unordered_map<std::uint64_t, Order> orders_;
    Queues bids_, asks_;
};
