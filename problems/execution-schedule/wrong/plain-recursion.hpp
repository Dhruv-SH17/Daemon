#pragma once
#include <algorithm>
#include <cstddef>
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

inline std::optional<SellPlan> from(const std::vector<Slot>& slots, std::size_t t, int left, int cap) {
    if (t == slots.size()) return left == 0 ? std::optional(SellPlan{0, {}}) : std::nullopt;
    std::optional<SellPlan> best;
    for (int q = 0; q <= std::min(left, cap); ++q) {
        auto p = from(slots, t + 1, left - q, cap);
        if (!p) continue;
        p->cost += slots[t].impact * q * q + (q > 0 ? slots[t].fee : 0) + slots[t].risk * (left - q);
        p->sells.insert(p->sells.begin(), q);
        if (!best || p->cost < best->cost) best = std::move(p);
    }
    return best;
}

inline std::optional<SellPlan> cheapest_schedule(const std::vector<Slot>& slots, int lots, int max_per_slot) { return from(slots, 0, lots, max_per_slot); }
