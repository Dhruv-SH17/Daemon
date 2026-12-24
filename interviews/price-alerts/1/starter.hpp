#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

enum class When { AtOrAbove, AtOrBelow };

class PriceAlerts {
public:
    // Returns false, and changes nothing, if an alert with this id is waiting.
    bool add(std::uint64_t id, When when, std::int64_t price) {
        (void)id, (void)when, (void)price;
        return false;  // TODO
    }

    // Returns the ids of the alerts that this price sets off, in the order they were added, and forgets them.
    std::vector<std::uint64_t> on_price(std::int64_t price) {
        (void)price;
        return {};  // TODO
    }

    std::size_t size() const { return 0; }  // TODO
};
