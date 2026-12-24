## Task

A large order trades with one price level after another, which is called **sweeping** the book. Work out what it would cost.

```cpp
enum class Side { buy, sell };
struct Level { std::int64_t price; std::uint32_t qty; };  // price in ticks

struct Sweep {
    std::uint64_t filled = 0;  // units traded
    std::int64_t value = 0;    // sum of price * quantity over the trades, in ticks
    std::int64_t worst = 0;    // price of the last trade, or 0 if nothing traded
};

Sweep sweep(Side side, std::span<const Level> levels, std::uint64_t qty,
            std::optional<std::int64_t> limit);

double slippage_bps(Side side, double mid, const Sweep& s);
```

## Requirements

**`sweep`** trades up to `qty` units. `side` is the side of the incoming order. `levels` is the opposite side of the book, best price first.

- Take as much as possible from each level before moving to the next.
- If `limit` is set, a buy never pays more than it, and a sell never accepts less. Trading exactly at the limit is allowed.
- Stop when the order is filled, the book runs out, or the limit is reached.

**`slippage_bps`** is how much worse the average trade price is than `mid`, in **basis points** of `mid`. One basis point is 0.01%. It's positive when the order did worse than `mid`: a buy above it, or a sell below it. `mid` is positive and `s.filled` is at least 1.

Totals fit in 64 bits, but a price times a quantity may not fit in 32.

## Example

```cpp
const std::vector<Level> asks{{101, 100}, {102, 200}, {105, 500}};
sweep(Side::buy, asks, 250, {});   // filled 250, value 25400, worst 102
sweep(Side::buy, asks, 900, 102);  // filled 300, value 30500, worst 102
slippage_bps(Side::buy, 100.0, {250, 25400, 102});  // average 101.6, so 160
```
