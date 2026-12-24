// The desk's blotter: every trade of the day, and the positions that they add up to.
// Trades are often changed after they're done, so each message is a new trade or a change to an old one.
//
//   N|id|book|symbol|B|qty|price   a new trade: B for a buy, S for a sell
//   C|id|qty|price                 a correction: the right quantity and price
//   M|id|book                      the trade belongs to another book
//   B|id                           a bust: the trade doesn't count any more
//   R|id                           reinstates a trade that was busted
//   P|symbol|price                 the price to value positions at
//
// Prices are in cents.
#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

enum class Side : std::uint8_t { buy, sell };

enum class Reply : std::uint8_t { ok, malformed, duplicate, unknown_trade, over_limit, no_change };

struct Limits {
    std::int64_t max_qty = 100'000;
    std::int64_t max_price = 10'000'000;
    std::int64_t max_notional = 50'000'000'000;  // quantity times price
};

struct Trade {
    std::uint64_t id = 0;
    std::string book;
    std::string symbol;
    Side side = Side::buy;
    std::int64_t qty = 0;
    std::int64_t price = 0;
    bool busted = false;

    bool operator==(const Trade&) const = default;
};

struct Position {
    std::int64_t qty = 0;   // negative when short
    std::int64_t cash = 0;  // what was received, less what was paid

    bool operator==(const Position&) const = default;
};

// ---------- Parsing ----------

// The fields of one message. Asking for one that isn't there gives an empty string.
class Fields {
public:
    explicit Fields(std::string_view line) {
        while (true) {
            const std::size_t bar = line.find('|');
            if (count_ < at_.size()) at_[count_] = line.substr(0, bar);
            ++count_;
            if (bar == std::string_view::npos) return;
            line.remove_prefix(bar + 1);
        }
    }

    std::size_t count() const { return count_; }
    std::string_view text(std::size_t i) const { return i < at_.size() ? at_[i] : std::string_view{}; }

    template <class Int>
    bool number(std::size_t i, Int& out) const {
        const std::string_view s = text(i);
        const auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), out);
        return error == std::errc{} && end == s.data() + s.size();
    }

private:
    std::array<std::string_view, 7> at_;
    std::size_t count_ = 0;
};

// ---------- Trades ----------

// Every trade of the day, including those that were busted.
class TradeStore {
public:
    // Returns false if there's already a trade with this id.
    bool add(const Trade& trade) { return trades_.try_emplace(trade.id, trade).second; }

    const Trade* find(std::uint64_t id) const {
        const auto it = trades_.find(id);
        return it == trades_.end() ? nullptr : &it->second;
    }

    // For changing a trade. Remember to take it out of the positions first, and to put it back afterwards.
    Trade* edit(std::uint64_t id) {
        const auto it = trades_.find(id);
        return it == trades_.end() ? nullptr : &it->second;
    }

    const std::map<std::uint64_t, Trade>& all() const { return trades_; }

private:
    std::map<std::uint64_t, Trade> trades_;
};

// ---------- Positions ----------

// The sum of the trades for each book and symbol.
class PositionTable {
public:
    using Key = std::pair<std::string, std::string>;  // book, symbol

    void add(const Trade& t) { change(t, 1); }
    void remove(const Trade& t) { change(t, -1); }

    Position get(const std::string& book, const std::string& symbol) const {
        const auto it = positions_.find(Key(book, symbol));
        return it == positions_.end() ? Position{} : it->second;
    }

    const std::map<Key, Position>& all() const { return positions_; }

private:
    void change(const Trade& t, std::int64_t sign) {
        const std::int64_t bought = t.side == Side::buy ? sign * t.qty : -sign * t.qty;
        Position& p = positions_[Key(t.book, t.symbol)];
        p.qty += bought;
        p.cash -= bought * t.price;
    }

    std::map<Key, Position> positions_;
};

// ---------- Blotter ----------

class Blotter {
public:
    explicit Blotter(Limits limits = {}) : limits_(limits) {}

    // Handles one message. A message that isn't `ok` changes nothing.
    Reply on_message(std::string_view line) {
        const Fields f(line);
        const std::string_view type = f.text(0);
        if (type == "P" && f.count() == 3) return on_price(f);
        std::uint64_t id = 0;
        if (!f.number(1, id)) return Reply::malformed;
        if (type == "N" && f.count() == 7) return on_new(id, f);
        if (type == "C" && f.count() == 4) return on_correct(id, f);
        if (type == "M" && f.count() == 3) return on_move(id, f);
        if (type == "B" && f.count() == 2) return on_bust(id);
        if (type == "R" && f.count() == 2) return on_reinstate(id);
        return Reply::malformed;
    }

    // ---------- Queries ----------

    // Null if there's no such trade.
    const Trade* trade(std::uint64_t id) const { return store_.find(id); }

    // The sum of the trades that count. All zeros if there aren't any.
    Position position(const std::string& book, const std::string& symbol) const { return positions_.get(book, symbol); }

    // The same for the whole desk: the sum over every book.
    Position desk_position(const std::string& symbol) const {
        Position total;
        for (const auto& [key, p] : positions_.all()) {
            if (key.second != symbol) continue;
            total.qty += p.qty;
            total.cash += p.cash;
        }
        return total;
    }

    // How many of a book's trades count.
    std::size_t live_trades(const std::string& book) const {
        const auto it = live_.find(book);
        return it == live_.end() ? 0 : it->second;
    }

    // Cash, plus what the positions are worth. A symbol without a price is worth nothing.
    std::int64_t profit(const std::string& book) const {
        std::int64_t total = 0;
        for (auto it = positions_.all().lower_bound({book, ""}); it != positions_.all().end() && it->first.first == book; ++it) {
            total += it->second.cash + it->second.qty * price_of(it->first.second);
        }
        return total;
    }

    // Every symbol that has a price, in order.
    std::vector<std::string> priced_symbols() const {
        std::vector<std::string> symbols;
        for (const auto& [symbol, price] : prices_) symbols.push_back(symbol);
        return symbols;
    }

    // One line for each position that has been traded, then one for each busted trade.
    std::string report() const {
        std::ostringstream out;
        for (const auto& [key, p] : positions_.all()) {
            if (p == Position{}) continue;
            out << key.first << ' ' << key.second << ' ' << p.qty << " cash " << p.cash << '\n';
        }
        for (const auto& [id, t] : store_.all()) {
            if (t.busted) out << "busted " << id << '\n';
        }
        return out.str();
    }

    // The largest trades that count, by notional. Equal ones are in order of id.
    std::vector<Trade> largest(std::size_t n) const {
        std::vector<Trade> trades;
        for (const auto& [id, t] : store_.all()) {
            if (!t.busted) trades.push_back(t);
        }
        std::stable_sort(trades.begin(), trades.end(), [](const Trade& a, const Trade& b) { return a.qty * a.price > b.qty * b.price; });
        if (trades.size() > n) trades.erase(trades.begin() + static_cast<std::ptrdiff_t>(n), trades.end());
        return trades;
    }

private:
    Reply on_new(std::uint64_t id, const Fields& f) {
        Trade t{.id = id, .book = std::string(f.text(2)), .symbol = std::string(f.text(3))};
        const std::string_view side = f.text(4);
        if (t.book.empty() || t.symbol.empty() || (side != "B" && side != "S")) return Reply::malformed;
        t.side = side == "B" ? Side::buy : Side::sell;
        if (!f.number(5, t.qty) || !f.number(6, t.price)) return Reply::malformed;
        if (!within_limits(t.qty, t.price)) return Reply::over_limit;
        if (!store_.add(t)) return Reply::duplicate;
        positions_.add(t);
        ++live_[t.book];
        return Reply::ok;
    }

    Reply on_correct(std::uint64_t id, const Fields& f) {
        std::int64_t qty = 0, price = 0;
        if (!f.number(2, qty) || !f.number(3, price)) return Reply::malformed;
        Trade* t = store_.edit(id);
        if (!t) return Reply::unknown_trade;
        if (t->qty == qty && t->price == price) return Reply::no_change;
        positions_.remove(*t);
        if (!within_limits(qty, price)) {
            positions_.add(*t);
            return Reply::over_limit;
        }
        t->qty = qty;
        t->price = price;
        positions_.add(*t);
        return Reply::ok;
    }

    Reply on_move(std::uint64_t id, const Fields& f) {
        const std::string book(f.text(2));
        if (book.empty()) return Reply::malformed;
        Trade* t = store_.edit(id);
        if (!t) return Reply::unknown_trade;
        if (t->book == book) return Reply::no_change;
        positions_.remove(*t);
        --live_[t->book];
        t->book = book;
        positions_.add(*t);
        ++live_[t->book];
        return Reply::ok;
    }

    Reply on_bust(std::uint64_t id) {
        Trade* t = store_.edit(id);
        if (!t) return Reply::unknown_trade;
        if (t->busted) return Reply::no_change;
        positions_.remove(*t);
        t->busted = true;
        --live_[t->book];
        return Reply::ok;
    }

    Reply on_reinstate(std::uint64_t id) {
        Trade* t = store_.edit(id);
        if (!t) return Reply::unknown_trade;
        if (!t->busted) return Reply::no_change;
        t->busted = false;
        positions_.add(*t);
        ++live_[t->book];
        return Reply::ok;
    }

    Reply on_price(const Fields& f) {
        std::int64_t price = 0;
        if (f.text(1).empty() || !f.number(2, price) || price <= 0) return Reply::malformed;
        prices_[std::string(f.text(1))] = price;
        return Reply::ok;
    }

    bool within_limits(std::int64_t qty, std::int64_t price) const {
        if (qty <= 0 || price <= 0) return false;
        if (qty > limits_.max_qty || price > limits_.max_price) return false;
        return qty <= limits_.max_notional / price;
    }

    std::int64_t price_of(const std::string& symbol) const {
        const auto it = prices_.find(symbol);
        return it == prices_.end() ? 0 : it->second;
    }

    Limits limits_;
    TradeStore store_;
    PositionTable positions_;
    std::map<std::string, std::size_t> live_;  // how many trades of each book aren't busted
    std::map<std::string, std::int64_t> prices_;
};
