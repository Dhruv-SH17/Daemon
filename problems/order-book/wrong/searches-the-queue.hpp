#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <list>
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

// Correct results, but every cancel, reduce and modify walks the queue at that price.
class OrderBook {
    struct Order { std::uint64_t id; std::uint32_t qty; };
    struct Queue { Level total{}; std::list<Order> orders; };
    using Queues = std::map<std::int64_t, Queue>;
    struct Where { Side side; std::int64_t price; };

    static std::int64_t key(Side s, std::int64_t p) { return s == Side::buy ? ~p : p; }
    Queues& queues(Side s) { return s == Side::buy ? bids_ : asks_; }
    const Queues& queues(Side s) const { return s == Side::buy ? bids_ : asks_; }
    static auto find(Queue& q, std::uint64_t id) {
        return std::find_if(q.orders.begin(), q.orders.end(), [id](const Order& o) { return o.id == id; });
    }
    std::optional<Level> best(Side s) const {
        if (queues(s).empty()) return std::nullopt;
        return queues(s).begin()->second.total;
    }

public:
    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty) {
        if (qty == 0 || !where_.try_emplace(id, Where{side, price}).second) return false;
        Queue& q = queues(side)[key(side, price)];
        q.total.price = price;
        q.total.qty += qty;
        ++q.total.orders;
        q.orders.push_back({id, qty});
        return true;
    }
    bool cancel(std::uint64_t id) {
        const auto it = where_.find(id);
        if (it == where_.end()) return false;
        const Where w = it->second;
        Queue& q = queues(w.side).at(key(w.side, w.price));
        const auto o = find(q, id);
        q.total.qty -= o->qty;
        q.orders.erase(o);
        if (--q.total.orders == 0) queues(w.side).erase(key(w.side, w.price));
        where_.erase(it);
        return true;
    }
    bool reduce(std::uint64_t id, std::uint32_t by) {
        const auto it = where_.find(id);
        if (it == where_.end() || by == 0) return false;
        Queue& q = queues(it->second.side).at(key(it->second.side, it->second.price));
        const auto o = find(q, id);
        if (by >= o->qty) return cancel(id);
        o->qty -= by;
        q.total.qty -= by;
        return true;
    }
    bool modify(std::uint64_t id, std::int64_t price, std::uint32_t qty) {
        const auto it = where_.find(id);
        if (it == where_.end() || qty == 0) return false;
        const Where w = it->second;
        Queue& q = queues(w.side).at(key(w.side, w.price));
        const auto o = find(q, id);
        if (price == w.price && qty <= o->qty) {
            q.total.qty -= o->qty - qty;
            o->qty = qty;
            return true;
        }
        cancel(id);
        return add(id, w.side, price, qty);
    }
    std::optional<Level> best_bid() const { return best(Side::buy); }
    std::optional<Level> best_ask() const { return best(Side::sell); }
    std::size_t depth(Side side, std::span<Level> out) const {
        std::size_t n = 0;
        for (const auto& [k, q] : queues(side)) {
            if (n == out.size()) break;
            out[n++] = q.total;
        }
        return n;
    }
    std::optional<std::uint64_t> front(Side side) const {
        if (queues(side).empty()) return std::nullopt;
        return queues(side).begin()->second.orders.front().id;
    }
    std::size_t size() const { return where_.size(); }

private:
    std::unordered_map<std::uint64_t, Where> where_;
    Queues bids_, asks_;
};
