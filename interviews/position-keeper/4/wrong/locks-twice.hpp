#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

enum class Side { Buy, Sell };

struct Fill {
    std::uint64_t id;
    std::string symbol;
    Side side;
    std::int64_t quantity;  // more than 0
    std::int64_t price;     // in ticks
    std::int64_t time;      // when it traded, in nanoseconds
};

struct Position {
    std::string symbol;
    std::int64_t position;
    std::int64_t cash;  // what selling brought in, minus what buying cost
};

class Positions {
public:
    bool apply(const Fill& fill) { return apply_all({&fill, 1}) == 1; }

    // No other thread sees some of the fills without the rest.
    std::size_t apply_all(std::span<const Fill> fills) {
        const std::lock_guard lock(mutex_);
        std::size_t added = 0;
        for (const Fill& f : fills) added += apply_locked(f);
        return added;
    }

    std::vector<Position> snapshot() const {
        std::vector<Position> all;
        {
            const std::lock_guard lock(mutex_);
            all.reserve(by_symbol_.size());
            for (const auto& [symbol, h] : by_symbol_) all.push_back({symbol, h.position, h.cash});
        }
        std::ranges::sort(all, {}, &Position::symbol);
        return all;
    }

    bool bust(std::uint64_t id) {
        const std::lock_guard lock(mutex_);
        Applied* f = live(id);
        if (!f) return false;
        remove(*f);
        f->bought = 0;  // kept, so that a repeat of the fill is still recognised
        return true;
    }

    bool correct(std::uint64_t id, std::int64_t quantity, std::int64_t price) {
        const std::lock_guard lock(mutex_);
        Applied* f = live(id);
        if (!f) return false;
        remove(*f);
        f->bought = f->bought > 0 ? quantity : -quantity;
        f->price = price;
        add(*f);
        return true;
    }

    std::int64_t position(std::string_view symbol) const {
        const std::lock_guard lock(mutex_);
        const auto it = by_symbol_.find(symbol);
        return it == by_symbol_.end() ? 0 : it->second.position;
    }

    std::int64_t position_at(std::string_view symbol, std::int64_t time) const {
        const std::lock_guard lock(mutex_);
        const auto it = by_symbol_.find(symbol);
        if (it == by_symbol_.end()) return 0;
        const std::vector<Point>& h = it->second.history;
        const auto after = std::ranges::upper_bound(h, time, {}, &Point::time);
        return after == h.begin() ? 0 : std::prev(after)->position;
    }

    std::int64_t pnl(std::string_view symbol, std::int64_t mark) const {
        const std::lock_guard lock(mutex_);
        const auto it = by_symbol_.find(symbol);
        return it == by_symbol_.end() ? 0 : it->second.cash + it->second.position * mark;
    }

private:
    struct Point {
        std::int64_t time;
        std::int64_t position;  // from this time until the next point
    };
    struct Holding {
        std::int64_t position = 0;
        std::int64_t cash = 0;  // what selling brought in, minus what buying cost
        std::vector<Point> history;  // sorted by time, with one point for each time
    };

    struct Applied {
        Holding* holding = nullptr;  // elements of an unordered_map don't move
        std::int64_t bought = 0;     // negative for a sale, and 0 once busted
        std::int64_t price = 0;
        std::int64_t time = 0;
    };

    bool apply_locked(const Fill& fill) {
        const std::lock_guard lock(mutex_);
        return apply_one(fill);
    }

    // The private functions are all called with the lock held.
    bool apply_one(const Fill& fill) {
        const auto [entry, fresh] = fills_.try_emplace(fill.id);
        if (!fresh) return false;
        const std::int64_t bought = fill.side == Side::Buy ? fill.quantity : -fill.quantity;
        entry->second = {&by_symbol_[fill.symbol], bought, fill.price, fill.time};
        add(entry->second);
        return true;
    }

    static void add(const Applied& f) { change(f, f.bought); }
    static void remove(const Applied& f) { change(f, -f.bought); }

    static void change(const Applied& f, std::int64_t bought) {
        Holding& h = *f.holding;
        h.position += bought;
        h.cash -= bought * f.price;
        // Nearly always at the end, so the search and the loop below touch one element.
        auto at = h.history.end();
        while (at != h.history.begin() && std::prev(at)->time >= f.time) --at;
        if (at == h.history.end() || at->time != f.time) {
            const std::int64_t before = at == h.history.begin() ? 0 : std::prev(at)->position;
            at = h.history.insert(at, {f.time, before});
        }
        for (; at != h.history.end(); ++at) at->position += bought;
    }

    // The fill with this id, or null if it's unknown or busted.
    Applied* live(std::uint64_t id) {
        const auto it = fills_.find(id);
        return it == fills_.end() || it->second.bought == 0 ? nullptr : &it->second;
    }

    // Lets a string_view be looked up without making a string.
    struct Hash {
        using is_transparent = void;
        std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
    };
    mutable std::mutex mutex_;  // guards everything below
    std::unordered_map<std::string, Holding, Hash, std::equal_to<>> by_symbol_;
    std::unordered_map<std::uint64_t, Applied> fills_;
};
