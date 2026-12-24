## Task

If far more is waiting to buy than to sell, the next price move is more likely to be up. Turn that into two numbers.

```cpp
struct Level { std::int64_t price; std::uint32_t qty; };

double imbalance(std::span<const Level> bids, std::span<const Level> asks, std::size_t depth);
std::optional<double> microprice(Level best_bid, Level best_ask);
```

## Requirements

**`imbalance`** compares the total bid quantity `B` with the total ask quantity `A`, over the best `depth` levels of each side:

```text
(B - A) / (B + A)
```

- It's between -1 (only sellers) and 1 (only buyers). If both totals are 0, return 0.
- Both sides are given best first. A side may have fewer than `depth` levels, or none.

**`microprice`** is the average of the best bid and ask prices, each weighted by the quantity on the **other** side:

```text
(bid_price * ask_qty + ask_price * bid_qty) / (bid_qty + ask_qty)
```

- If both quantities are 0, return `std::nullopt`.

Quantities can be as large as a `uint32_t` allows, and prices can be up to 1e12 ticks. The relative error must be under 1e-12.

## Example

```cpp
const std::vector<Level> bids{{100, 900}, {99, 100}}, asks{{101, 100}, {102, 500}};
imbalance(bids, asks, 1);        // 0.8
imbalance(bids, asks, 2);        // (1000 - 600) / 1600 = 0.25
microprice(bids[0], asks[0]);    // 100.9: close to the ask, as buyers dominate
```
