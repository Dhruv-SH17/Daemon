## Prerequisites

**What you should already know**

- What a cache line is
- That CPUs guess which way a branch will go, and lose time when they're wrong
- Integer arithmetic with `bool` values

**What to study first**

- [AoS and SoA](https://en.wikipedia.org/wiki/AoS_and_SoA), two ways to lay out the same records
- [Branch predictors](https://en.wikipedia.org/wiki/Branch_predictor), and why random data is the worst case
- [Automatic vectorisation in GCC](https://gcc.gnu.org/projects/tree-ssa/vectorization.html), and what stops it
- In Daemon: problem 23, Cache-Friendly Matrix Multiply

## Task

You have a day of trades as an array of structs. A research query asks: of the trades priced between `lo` and `hi`, how many were there, what was their total volume, and what was their total notional (price times quantity)?

Copy the fields you need into a **struct of arrays**, then write the query without a branch that depends on the price.

```cpp
struct Trade {                         // provided: 64 bytes, one cache line
    std::int64_t ts;
    std::int64_t price;                // in ticks
    std::int32_t qty;
    std::uint32_t instrument;
    std::uint64_t order_id;
    std::uint64_t match_id;
    char account[24];
};

struct TradeColumns {                  // provided
    std::vector<std::int64_t> price;
    std::vector<std::int32_t> qty;
};

struct Totals {                        // provided
    std::int64_t count = 0;
    std::int64_t volume = 0;
    std::int64_t notional = 0;
};

TradeColumns to_columns(std::span<const Trade> trades);
Totals aggregate(const TradeColumns& c, std::int64_t lo, std::int64_t hi);
```

## Requirements

- `to_columns` copies the price and quantity of every trade, in order. Element `i` of each vector belongs to trade `i`.
- `aggregate` includes the trades with `lo <= price <= hi`. If `lo > hi`, there are none.
- With 1,000,000 trades at random prices, half of them in range, `aggregate` must be at least twice as fast as a loop over the structs with an `if`.
- Its time must not depend on whether the data is predictable: random prices may take at most twice as long as sorted ones.

## Constraints

- Quantities are positive.
- The three totals, and each included trade's notional, fit in 64 bits.
- A price that is **out of range** can be anything, up to the limits of `std::int64_t`. Signed overflow is undefined behaviour, so take care with what you compute for trades you reject.

## Example

```cpp
// (price, qty): (100, 5), (105, 7), (110, 1), (120, 9)
const TradeColumns c = to_columns(trades);
aggregate(c, 105, 110);  // count 2, volume 8, notional 845
```

## Why this matters

Two effects make the obvious loop slow, and you should be able to explain both.

- **Memory.** It loads 64 bytes per trade to use 12.
- **Branch prediction.** The CPU guesses the outcome of each `if` before it knows the price. When half the trades pass at random, it guesses wrong about half the time, and each wrong guess throws away a dozen or more cycles of work.

Tick databases and research tools store data by column for the first reason, and their inner loops avoid branches for the second.
