## Prerequisites

**What you should already know**

- Filling a two-dimensional table, where each row depends on the one before
- **Market impact:** selling a lot at once pushes the price against you, so cost grows faster than size

**What to study first**

- In Daemon: the lesson on [dynamic programming](/learn/dynamic-programming), and its drills on trades with a fee and child orders

## Task

You must sell a position over a fixed number of time slots. Selling quickly is expensive because of market impact. Selling slowly is risky, because you hold the position for longer. Find the cheapest schedule.

```cpp
struct Slot {
    std::int64_t impact;  // selling q lots here costs impact * q * q
    std::int64_t fee;     // paid once if anything is sold here
    std::int64_t risk;    // paid for each lot still unsold after this slot
};

struct SellPlan {
    std::int64_t cost;
    std::vector<int> sells;  // lots to sell in each slot
};

std::optional<SellPlan> cheapest_schedule(const std::vector<Slot>& slots, int lots, int max_per_slot);
```

## Requirements

- Every lot must be sold by the end of the last slot. At most `max_per_slot` lots can be sold in one slot, and you can't buy.
- The cost of a slot in which you sell `q` lots and are left with `r` is `impact * q * q + (q > 0 ? fee : 0) + risk * r`. The cost of a plan is the sum over all its slots.
- Return the lowest possible cost, with a plan that has that cost. If several do, any of them is accepted. `sells` has one entry per slot.
- Return `std::nullopt` if it can't be done.
- Aim for O(slots x lots x max_per_slot) time or better.

## Constraints

- 0 to 100 slots, `lots` from 0 to 1,000, and `max_per_slot` from 0 to 1,000.
- `impact` and `risk` are from 0 to 10^6, and `fee` is from 0 to 10^9.

## Example

```cpp
// No fees: spread the lots out
cheapest_schedule({{1, 0, 1}, {1, 0, 1}}, 4, 4);      // cost 10, sells {2, 2}
// A fee of 100 makes one trade better than two
cheapest_schedule({{1, 100, 1}, {1, 100, 1}}, 4, 4);  // cost 116, sells {4, 0}
cheapest_schedule({{1, 0, 1}}, 4, 3);                 // nullopt: at most 3 can be sold
```

## Why this matters

This is the optimal execution problem in miniature. The well-known Almgren-Chriss model balances the same two costs, impact and risk, and has a formula for the answer. Fees and limits break the formula, but not the dynamic programme. It tests the most important skill in dynamic programming: deciding what the state is.
