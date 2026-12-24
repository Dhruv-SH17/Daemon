## Task

Write one side of an order book as a sorted `std::vector` of price levels.

```cpp
enum class Side { buy, sell };
struct Level { std::int64_t price; std::uint64_t qty; };

class PriceLadder {
public:
    explicit PriceLadder(Side side);

    void set(std::int64_t price, std::uint64_t qty);  // qty 0 removes the level
    std::optional<Level> best() const;
    Level at(std::size_t i) const;                    // 0 is the best level
    std::size_t size() const;
    std::uint64_t available(std::int64_t limit) const;
};
```

## Requirements

- `set` gives the level at `price` its new total quantity, adding the level if it's new. A quantity of 0 removes it, and does nothing if there's no such level.
- The best level is the highest price for a `buy` ladder, and the lowest for a `sell` ladder. `at(1)` is the second best, and so on. `at` is only called with `i < size()`.
- `available(limit)` is the total quantity at `limit` or better. For a buy ladder that means prices of `limit` or higher. For a sell ladder it means `limit` or lower.
- Keep the levels in one sorted `std::vector`, and use binary search in `set`. Arrange it so that a change at the best price moves as few elements as possible. `std::map` and `std::set` aren't allowed.
- Totals fit in 64 bits.

## Example

```cpp
PriceLadder bids(Side::buy);
bids.set(100, 5);
bids.set(102, 7);
bids.set(101, 9);
bids.best();          // {102, 7}
bids.available(101);  // 16
bids.set(102, 0);
bids.best();          // {101, 9}
```
