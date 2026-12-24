#pragma once
#include <cstdint>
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
    (void)slots, (void)lots, (void)max_per_slot;  // TODO
    return SellPlan{-1, {}};
}
