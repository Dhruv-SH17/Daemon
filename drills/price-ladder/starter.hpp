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
        (void)price; (void)qty;  // TODO
    }

    std::optional<Level> best() const { return std::nullopt; }  // TODO

    Level at(std::size_t i) const {
        (void)i;  // TODO
        return {};
    }

    std::size_t size() const { return levels_.size(); }

    std::uint64_t available(std::int64_t limit) const {
        (void)limit;  // TODO
        return 0;
    }

private:
    Side side_;
    std::vector<Level> levels_;
};
