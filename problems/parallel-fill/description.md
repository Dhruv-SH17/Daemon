## Prerequisites

**What you should already know**

- Integer division, and when a 64-bit sum overflows
- Binary search over an array

**What to study first**

- In Daemon: the lesson on [binary search](/learn/binary-search), especially searching on the answer

## Task

Split an order between venues that work at the same time, so that the whole order is filled as early as possible.

```cpp
struct Venue {
    std::int64_t latency;  // time before it starts filling
    std::int64_t per_lot;  // time to fill each lot
};

struct FillPlan {
    std::int64_t time;                // when the last lot is filled
    std::vector<std::int64_t> lots;   // how many go to each venue
};

FillPlan fastest_fill(const std::vector<Venue>& venues, std::int64_t lots);
```

A venue that is given `k` lots, with `k > 0`, finishes them at time `latency + k * per_lot`.

## Requirements

- `time` is the earliest whole time by which every lot can be filled.
- `plan.lots` has one entry per venue, none negative. They add up to exactly `lots`, and every venue finishes by `time`. Any such split is accepted.
- Your arithmetic must not overflow. Signed overflow is undefined behaviour, and the judge detects it.

## Constraints

- There are 1 to 100,000 venues.
- `lots` is from 1 to 10^12.
- `latency` is from 0 to 10^15, and `per_lot` from 1 to 10^6.

So handling the lots one at a time is far too slow.

## Example

```cpp
fastest_fill({{0, 3}, {4, 1}}, 5);
// time 7, lots {2, 3}: the first venue fills lots at 3 and 6, the second at 5, 6 and 7
```

## Why this matters

"Smallest maximum" and "earliest time by which" nearly always mean a binary search on the answer. It's one of the most useful patterns to recognise, because the direct approach looks hard and the check is easy. The overflow trap is realistic too: quantities times nanoseconds fill 64 bits sooner than you'd expect.
