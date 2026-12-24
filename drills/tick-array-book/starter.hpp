#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

enum class Side { buy, sell };

class TickArrayBook {
public:
    TickArrayBook(std::int64_t min_price, std::size_t levels) {
        (void)min_price; (void)levels;  // TODO
    }

    bool add(Side side, std::int64_t price, std::uint64_t qty) {
        (void)side; (void)price; (void)qty;  // TODO
        return false;
    }

    bool remove(Side side, std::int64_t price, std::uint64_t qty) {
        (void)side; (void)price; (void)qty;  // TODO
        return false;
    }

    std::optional<std::int64_t> best(Side side) const {
        (void)side;  // TODO
        return std::nullopt;
    }

    std::uint64_t qty_at(Side side, std::int64_t price) const {
        (void)side; (void)price;  // TODO
        return 0;
    }
};
