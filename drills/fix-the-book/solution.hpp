#pragma once
#include <algorithm>
#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

enum class Side { buy, sell };

class MiniBook {
    struct Order { Side side; std::int64_t price; std::uint32_t qty; };
    using Levels = std::map<std::int64_t, std::list<std::uint64_t>>;  // price to ids, front first

public:
    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty) {
        if (qty == 0 || orders_.count(id)) return false;
        orders_[id] = {side, price, qty};
        levels(side)[price].push_back(id);
        return true;
    }

    bool reduce(std::uint64_t id, std::uint32_t by) {
        const auto it = orders_.find(id);
        if (it == orders_.end() || by == 0) return false;
        if (by >= it->second.qty) erase(it);  // fix 1: an unsigned subtraction would wrap round
        else it->second.qty -= by;
        return true;
    }

    bool replace(std::uint64_t id, std::int64_t price, std::uint32_t qty) {
        const auto it = orders_.find(id);
        if (it == orders_.end() || qty == 0) return false;
        if (price == it->second.price && qty <= it->second.qty) {  // fix 2: more quantity loses its place
            it->second.qty = qty;
            return true;
        }
        const Side side = it->second.side;
        erase(it);
        return add(id, side, price, qty);
    }

    std::optional<std::int64_t> best(Side side) const {
        const Levels& l = side == Side::buy ? bids_ : asks_;
        if (l.empty()) return std::nullopt;
        return side == Side::buy ? l.rbegin()->first : l.begin()->first;  // fix 3: the lowest ask
    }

    std::uint64_t qty_at(Side side, std::int64_t price) const {
        std::uint64_t total = 0;
        for (std::uint64_t id : queue(side, price)) total += orders_.at(id).qty;
        return total;
    }

    std::vector<std::uint64_t> queue(Side side, std::int64_t price) const {
        const Levels& l = side == Side::buy ? bids_ : asks_;
        const auto it = l.find(price);
        if (it == l.end()) return {};
        return {it->second.begin(), it->second.end()};
    }

private:
    Levels& levels(Side side) { return side == Side::buy ? bids_ : asks_; }

    void erase(std::unordered_map<std::uint64_t, Order>::iterator it) {
        Levels& l = levels(it->second.side);
        const auto level = l.find(it->second.price);
        level->second.remove(it->first);
        if (level->second.empty()) l.erase(level);  // fix 4: an empty level must not be reported as the best
        orders_.erase(it);
    }

    std::unordered_map<std::uint64_t, Order> orders_;
    Levels bids_, asks_;
};
