#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

struct Slot {
    std::int64_t impact;  // selling q lots here costs impact * q * q
    std::int64_t fee;     // paid once if anything is sold here
    std::int64_t risk;    // paid for each lot still unsold after this slot
};

struct SellPlan {
    std::int64_t cost;
    std::vector<int> sells;  // lots to sell in each slot
};

inline std::optional<SellPlan> cheapest_schedule(const std::vector<Slot>& slots, int lots, int max_per_slot) {
    SellPlan p{0, std::vector<int>(slots.size(), 0)};
    for (int i = 0; i < lots; ++i) {
        std::size_t pick = slots.size();
        std::int64_t low = std::numeric_limits<std::int64_t>::max(), waited = 0;
        for (std::size_t t = 0; t < slots.size(); ++t) {
            const std::int64_t q = p.sells[t];
            const std::int64_t extra = slots[t].impact * (2 * q + 1) + (q == 0 ? slots[t].fee : 0) + waited;
            if (q < max_per_slot && extra < low) low = extra, pick = t;
            waited += slots[t].risk;
        }
        if (pick == slots.size()) return std::nullopt;
        ++p.sells[pick];
        p.cost += low;
    }
    return p;
}
