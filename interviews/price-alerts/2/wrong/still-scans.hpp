#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

enum class When { AtOrAbove, AtOrBelow };

class PriceAlerts {
public:
    bool add(std::uint64_t id, When when, std::int64_t price) {
        if (std::ranges::find(alerts_, id, &Alert::id) != alerts_.end()) return false;
        alerts_.push_back({id, when, price});
        return true;
    }

    std::vector<std::uint64_t> on_price(std::int64_t price) {
        std::vector<std::uint64_t> fired;
        std::erase_if(alerts_, [&](const Alert& a) {
            const bool fires = a.when == When::AtOrAbove ? price >= a.price : price <= a.price;
            if (fires) fired.push_back(a.id);
            return fires;
        });
        return fired;
    }

    bool cancel(std::uint64_t id) {
        return std::erase_if(alerts_, [&](const Alert& a) { return a.id == id; }) > 0;
    }

    std::size_t size() const { return alerts_.size(); }

private:
    struct Alert {
        std::uint64_t id;
        When when;
        std::int64_t price;
    };
    std::vector<Alert> alerts_;  // in the order they were added
};
