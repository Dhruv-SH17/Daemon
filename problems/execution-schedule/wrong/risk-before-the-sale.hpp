#pragma once
#include <algorithm>
#include <cstddef>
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
    constexpr std::int64_t kNever = std::numeric_limits<std::int64_t>::max();
    const auto states = static_cast<std::size_t>(lots) + 1;
    // best[r]: the lowest cost of the slots so far, ending with r lots unsold.
    std::vector<std::int64_t> best(states, kNever);
    best.back() = 0;
    std::vector<std::vector<int>> sold(slots.size(), std::vector<int>(states, 0));  // the choice behind each state

    for (std::size_t t = 0; t < slots.size(); ++t) {
        const Slot& s = slots[t];
        std::vector<std::int64_t> next(states, kNever);
        for (int left = 0; left <= lots; ++left) {
            for (int q = 0; q <= std::min(max_per_slot, lots - left); ++q) {
                const std::int64_t before = best[static_cast<std::size_t>(left + q)];
                if (before == kNever) continue;  // that state can't be reached
                const std::int64_t cost = before + s.impact * q * q + (q > 0 ? s.fee : 0) + s.risk * (left + q);
                if (cost < next[static_cast<std::size_t>(left)]) {
                    next[static_cast<std::size_t>(left)] = cost;
                    sold[t][static_cast<std::size_t>(left)] = q;
                }
            }
        }
        best = std::move(next);
    }
    if (best[0] == kNever) return std::nullopt;

    SellPlan plan{best[0], std::vector<int>(slots.size())};
    int left = 0;
    for (std::size_t t = slots.size(); t-- > 0;) {
        plan.sells[t] = sold[t][static_cast<std::size_t>(left)];
        left += plan.sells[t];
    }
    return plan;
}
