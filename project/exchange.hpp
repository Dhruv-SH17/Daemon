// A small simulated exchange, for tests and replays. This file is given to you, and can't be changed.
// It invents a random market from a seed, sends it as packets, and fills your orders when the market reaches them.
// Your own orders don't appear in the market data, which is simpler than a real exchange.
#pragma once
#include "types.hpp"
#include <algorithm>
#include <deque>
#include <functional>
#include <map>
#include <random>
#include <vector>

// Builds packets in the format that stage 1 describes.
class PacketWriter {
public:
    explicit PacketWriter(std::uint64_t seq) { put(seq, 8), put(0, 2); }

    PacketWriter& add(const AddOrder& m) {
        head('A', 32, m.instrument, m.time, m.id);
        put(m.side == Side::buy ? 'B' : 'S', 1), put(static_cast<std::uint32_t>(m.qty), 4), put(static_cast<std::uint64_t>(m.price), 8);
        return *this;
    }
    PacketWriter& add(const Execute& m) { head('E', 23, m.instrument, m.time, m.id), put(static_cast<std::uint32_t>(m.qty), 4); return *this; }
    PacketWriter& add(const Reduce& m) { head('X', 23, m.instrument, m.time, m.id), put(static_cast<std::uint32_t>(m.qty), 4); return *this; }
    PacketWriter& add(const Delete& m) { head('D', 19, m.instrument, m.time, m.id); return *this; }
    PacketWriter& add(const RefreshBegin& m) { head('R', 11, m.instrument, m.time); return *this; }
    PacketWriter& add(const RefreshEnd& m) { head('F', 11, m.instrument, m.time); return *this; }

    const std::vector<std::byte>& bytes() const { return bytes_; }

private:
    void put(std::uint64_t v, int size) {
        while (size-- > 0) bytes_.push_back(static_cast<std::byte>(v >> (8 * size)));
    }
    void head(char type, int length, Instrument i, std::uint64_t time) {
        ++count_;
        bytes_[8] = static_cast<std::byte>(count_ >> 8), bytes_[9] = static_cast<std::byte>(count_);
        put(static_cast<std::uint64_t>(length), 2), put(static_cast<unsigned char>(type), 1), put(i, 2), put(time, 8);
    }
    void head(char type, int length, Instrument i, std::uint64_t time, std::uint64_t id) { head(type, length, i, time), put(id, 8); }

    std::vector<std::byte> bytes_;
    unsigned count_ = 0;
};

class SimExchange {
public:
    SimExchange(unsigned seed, std::size_t instruments) : rng_(seed), books_(instruments) {
        for (std::size_t i = 0; i < instruments; ++i) books_[i].middle = 10'000 + 1'000 * static_cast<Price>(i);
    }

    // The next packet of market data. Any fills it causes are added to `events`.
    std::vector<std::byte> next_packet(std::uint64_t now) {
        PacketWriter w(seq_++);
        if (seq_ % 40 == 0) {
            const auto i = static_cast<Instrument>(seq_ / 40 % books_.size());
            w.add(RefreshBegin{i, now});
            for (const auto& [id, o] : books_[i].orders) w.add(AddOrder{i, now, id, o.side, o.qty, o.price});
            w.add(RefreshEnd{i, now});
        } else {
            for (int n = 1 + pick(4); n > 0; --n) event(static_cast<Instrument>(pick(static_cast<int>(books_.size()))), now, w);
        }
        return w.bytes();
    }

    // Your orders. Replies are added to `events`, in order. An order that would trade at once is rejected.
    void send(const NewOrder& o) {
        ++messages;
        const Bbo best = bbo(o.instrument);
        const bool crosses = o.side == Side::buy ? best.ask_qty > 0 && o.price >= best.ask : best.bid_qty > 0 && o.price <= best.bid;
        if (crosses || o.qty <= 0) return events.push_back(Rejected{o.id});
        mine_[o.id] = o;
    }
    void send(const CancelOrder& c) {
        ++messages;
        if (mine_.erase(c.id)) events.push_back(Cancelled{c.id});  // too late if it has already filled
    }

    Bbo bbo(Instrument i) const {
        const Book& b = books_[i];
        Bbo r;
        if (!b.bids.empty()) r.bid = b.bids.begin()->first, r.bid_qty = b.bids.begin()->second;
        if (!b.asks.empty()) r.ask = b.asks.begin()->first, r.ask_qty = b.asks.begin()->second;
        return r;
    }
    std::int64_t position(Instrument i) const { return books_[i].position; }
    std::int64_t cash(Instrument i) const { return books_[i].cash; }
    const std::map<std::uint64_t, NewOrder>& resting() const { return mine_; }

    std::deque<OrderEvent> events;  // waiting to be delivered to you
    std::uint64_t messages = 0;     // how many you've sent

private:
    struct Order { Side side; Qty qty; Price price; };
    struct Book {
        std::map<std::uint64_t, Order> orders;
        std::map<Price, std::int64_t, std::greater<>> bids;
        std::map<Price, std::int64_t> asks;
        Price middle = 0;
        std::int64_t position = 0, cash = 0;
    };

    int pick(int n) { return static_cast<int>(rng_() % static_cast<unsigned>(n)); }

    static void change(Book& b, const Order& o, std::int64_t by) {
        const auto apply = [&](auto& side) { if ((side[o.price] += by) == 0) side.erase(o.price); };
        if (o.side == Side::buy) apply(b.bids); else apply(b.asks);
    }

    void event(Instrument i, std::uint64_t now, PacketWriter& w) {
        Book& b = books_[i];
        const int what = b.orders.size() < 12 ? 0 : b.orders.size() > 28 ? 60 : pick(100);
        if (what < 55) return add(i, now, w);
        auto it = std::next(b.orders.begin(), pick(static_cast<int>(b.orders.size())));
        if (what < 80) {
            w.add(Delete{i, now, it->first});
            change(b, it->second, -it->second.qty), b.orders.erase(it);
        } else if (what < 88) {
            const Qty by = 1 + pick(it->second.qty);
            w.add(Reduce{i, now, it->first, by});
            take(b, it, by);
        } else {
            trade(i, now, w);
        }
    }

    void take(Book& b, std::map<std::uint64_t, Order>::iterator it, Qty by) {
        change(b, it->second, -by);
        if ((it->second.qty -= by) == 0) b.orders.erase(it);
    }

    void add(Instrument i, std::uint64_t now, PacketWriter& w) {
        Book& b = books_[i];
        b.middle += pick(3) - 1;
        Order o{pick(2) ? Side::buy : Side::sell, 1 + pick(20), 0};
        const Price away = 1 + pick(5);
        const Bbo best = bbo(i);
        if (o.side == Side::buy) o.price = best.ask_qty ? std::min(b.middle - away, best.ask - 1) : b.middle - away;
        else o.price = best.bid_qty ? std::max(b.middle + away, best.bid + 1) : b.middle + away;
        w.add(AddOrder{i, now, next_id_, o.side, o.qty, o.price});
        change(b, o, o.qty), b.orders.emplace(next_id_++, o);
        fill_mine(i, o.side, o.price, o.qty);
    }

    void trade(Instrument i, std::uint64_t now, PacketWriter& w) {
        Book& b = books_[i];
        const Side aggressor = pick(2) ? Side::buy : Side::sell;
        const Bbo best = bbo(i);
        const Price price = aggressor == Side::buy ? best.ask : best.bid;
        if ((aggressor == Side::buy ? best.ask_qty : best.bid_qty) == 0) return add(i, now, w);
        auto it = std::find_if(b.orders.begin(), b.orders.end(), [&](const auto& e) { return e.second.side != aggressor && e.second.price == price; });
        const Qty by = 1 + pick(it->second.qty);
        w.add(Execute{i, now, it->first, by});
        take(b, it, by);
        fill_mine(i, aggressor, price, by);
    }

    // Someone wants to trade `qty` at `price` or better, so any order of yours that's as good is filled.
    void fill_mine(Instrument i, Side aggressor, Price price, Qty qty) {
        for (auto it = mine_.begin(); it != mine_.end() && qty > 0;) {
            NewOrder& o = it->second;
            const bool hit = o.instrument == i && o.side != aggressor && (o.side == Side::buy ? o.price >= price : o.price <= price);
            if (!hit) { ++it; continue; }
            const Qty n = std::min(qty, o.qty);
            const std::int64_t sign = o.side == Side::buy ? 1 : -1;
            books_[i].position += sign * n, books_[i].cash -= sign * n * o.price;
            events.push_back(Filled{o.id, o.price, n});
            qty -= n, o.qty -= n;
            it = o.qty == 0 ? mine_.erase(it) : std::next(it);
        }
    }

    std::mt19937 rng_;
    std::vector<Book> books_;
    std::map<std::uint64_t, NewOrder> mine_;
    std::uint64_t seq_ = 1, next_id_ = 1;
};
