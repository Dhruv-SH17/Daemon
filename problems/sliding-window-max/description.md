## Prerequisites

**What you should already know**

- `std::deque`, and which operations on it are fast
- Big-O notation
- Integer overflow

**What to study first**

- [Amortised analysis](https://en.wikipedia.org/wiki/Amortized_analysis): why an operation that is sometimes slow can still be O(1) on average
- The simpler version of this problem, with a fixed number of items instead of a time window (LeetCode 239)

## Task

Track the highest and lowest traded price over the last `window` nanoseconds, as trades stream in.

```cpp
class RollingHighLow {
public:
    explicit RollingHighLow(std::int64_t window);

    void add(std::int64_t ts, std::int64_t price);  // record a trade
    void advance(std::int64_t now);                 // time passes with no trade

    std::optional<std::int64_t> high() const;
    std::optional<std::int64_t> low() const;
};
```

The window is a length of **time**, not a number of trades. It can hold any number of trades, including none.

## Requirements

- The current time is the largest timestamp passed to `add` or `advance` so far. It starts at 0.
- A trade at time `t` is in the window while `current time - t < window`. A trade that is exactly `window` old has expired.
- `high` and `low` return `std::nullopt` when the window is empty.
- `add` and `advance` throw `std::invalid_argument`, and change nothing, if their timestamp is before the current time. A timestamp equal to the current time is fine, so several trades can share one.
- The constructor throws `std::invalid_argument` if `window <= 0`.
- `add` and `advance` run in amortised O(1): one call may do more work, but n calls cost O(n) in total. `high` and `low` run in O(1).

## Constraints

- Timestamps are from 0 to `INT64_MAX`, and `window` can be as large as `INT64_MAX`. Your arithmetic must not overflow.
- Prices are integers, in ticks. They can be negative.

## Example

```cpp
RollingHighLow r(10);
r.add(100, 50);   // high 50, low 50
r.add(103, 70);   // high 70, low 50
r.add(108, 60);   // high 70, low 50
r.add(110, 65);   // high 70, low 60: the trade at 100 has expired
r.advance(118);   // high 65, low 65
```

## Why this matters

Rolling extremes are used for breakout signals, volatility estimates and price-band checks. The version with a fixed count is a well-known exercise. Real feeds need the time-based one: trades arrive in bursts, then stop, and old data must still expire. Watch the boundary conditions, as interviewers do.
