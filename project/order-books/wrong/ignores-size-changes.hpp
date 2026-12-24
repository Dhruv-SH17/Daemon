// Only reports a change when a best price moves, not when its quantity does.
#pragma once
#include "types.hpp"
#include <algorithm>
#include <functional>
#include <map>
#include <unordered_map>
#include <vector>

class Books {
public:
    explicit Books(std::size_t instruments) : books_(instruments) {}

    bool on(const AddOrder& m) {
        if (m.instrument >= books_.size() || m.qty <= 0) return false;
        if (!orders_.try_emplace(m.id, Order{m.instrument, m.side, m.qty, m.price}).second) return false;
        return change(m.instrument, m.side, m.price, m.qty);
    }
    bool on(const Execute& m) { return take(m.id, m.qty); }
    bool on(const Reduce& m) { return take(m.id, m.qty); }
    bool on(const Delete& m) {
        const auto it = orders_.find(m.id);
        return it != orders_.end() && take(m.id, it->second.qty);
    }

    bool on(const RefreshBegin& m) {
        if (m.instrument >= books_.size()) return false;
        std::erase_if(orders_, [&](const auto& e) { return e.second.instrument == m.instrument; });
        Book& b = books_[m.instrument];
        const bool was_valid = b.valid;
        b = Book{};
        b.valid = false, b.refreshing = true;
        return was_valid;
    }
    bool on(const RefreshEnd& m) {
        if (m.instrument >= books_.size() || !books_[m.instrument].refreshing) return false;
        books_[m.instrument].refreshing = false;
        return books_[m.instrument].valid = true;
    }

    void invalidate() {
        for (Book& b : books_) b.valid = b.refreshing = false;  // a refresh with a gap in it is incomplete too
    }

    bool valid(Instrument i) const { return books_[i].valid; }
    const Bbo& bbo(Instrument i) const { return books_[i].best; }
    std::size_t orders() const { return orders_.size(); }

private:
    struct Order { Instrument instrument; Side side; Qty qty; Price price; };
    struct Book {
        std::map<Price, std::int64_t, std::greater<>> bids;  // the best price comes first on both sides
        std::map<Price, std::int64_t> asks;
        Bbo best;
        bool valid = true;
        bool refreshing = false;  // a refresh has begun, and nothing has been lost since
    };

    bool take(std::uint64_t id, Qty qty) {
        const auto it = orders_.find(id);
        if (it == orders_.end() || qty <= 0) return false;
        Order& o = it->second;
        const Qty by = std::min(qty, o.qty);
        const Order copy = o;
        if ((o.qty -= by) == 0) orders_.erase(it);
        return change(copy.instrument, copy.side, copy.price, -by);
    }

    // Returns whether the best prices changed, in a book that can be trusted.
    bool change(Instrument i, Side side, Price price, std::int64_t by) {
        Book& b = books_[i];
        const Bbo before = b.best;
        if (side == Side::buy) update(b.bids, price, by, b.best.bid, b.best.bid_qty);
        else update(b.asks, price, by, b.best.ask, b.best.ask_qty);
        return b.valid && (b.best.bid != before.bid || b.best.ask != before.ask);
    }
    template <class Levels>
    static void update(Levels& levels, Price price, std::int64_t by, Price& best, std::int64_t& qty) {
        const auto it = levels.try_emplace(price, 0).first;
        if ((it->second += by) == 0) levels.erase(it);
        best = levels.empty() ? 0 : levels.begin()->first;
        qty = levels.empty() ? 0 : levels.begin()->second;
    }

    std::vector<Book> books_;
    std::unordered_map<std::uint64_t, Order> orders_;
};
