#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

enum class Side { buy, sell };
struct Level { std::int64_t price; std::uint64_t qty; };

class PriceLadder {
public:
    explicit PriceLadder(Side side) : side_(side) {}

    void set(std::int64_t price, std::uint64_t qty) {
        const auto it = std::lower_bound(levels_.begin(), levels_.end(), price,
                                         [this](const Level& l, std::int64_t p) { return worse(l.price, p); });
        const bool found = it != levels_.end() && it->price == price;
        if (qty == 0) {
            if (it != levels_.end()) levels_.erase(it);
        } else if (found) {
            it->qty = qty;
        } else {
            levels_.insert(it, Level{price, qty});
        }
    }

    std::optional<Level> best() const {
        if (levels_.empty()) return std::nullopt;
        return levels_.back();
    }

    Level at(std::size_t i) const { return levels_[levels_.size() - 1 - i]; }
    std::size_t size() const { return levels_.size(); }

    std::uint64_t available(std::int64_t limit) const {
        std::uint64_t total = 0;
        for (auto it = levels_.rbegin(); it != levels_.rend() && !worse(it->price, limit); ++it) total += it->qty;
        return total;
    }

private:
    bool worse(std::int64_t a, std::int64_t b) const { return side_ == Side::buy ? a < b : a > b; }

    Side side_;
    std::vector<Level> levels_;  // worst first, so that the busy end is the cheap end
};
