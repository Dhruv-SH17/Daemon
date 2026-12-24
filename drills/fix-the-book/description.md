## Task

A colleague wrote this small order book. It passes a quick look and is wrong in production. The starter holds their code, which has **four bugs**. Find and fix them.

```cpp
class MiniBook {
public:
    bool add(std::uint64_t id, Side side, std::int64_t price, std::uint32_t qty);
    bool reduce(std::uint64_t id, std::uint32_t by);
    bool replace(std::uint64_t id, std::int64_t price, std::uint32_t qty);

    std::optional<std::int64_t> best(Side side) const;
    std::uint64_t qty_at(Side side, std::int64_t price) const;
    std::vector<std::uint64_t> queue(Side side, std::int64_t price) const;  // ids, front first
};
```

## What it should do

- `add` puts an order at the back of the queue at its price. It returns `false` if the id is already in the book or `qty` is 0.
- `reduce` lowers an order's quantity, and the order keeps its place. If `by` is at least the quantity left, the order is removed. It returns `false` if the id isn't in the book or `by` is 0.
- `replace` gives an order a new price and quantity. It keeps its place only if the price is the same and the quantity doesn't rise. Otherwise it goes to the back of the queue at the new price. It returns `false` if the id isn't in the book or `qty` is 0.
- `best` is the highest buy price or the lowest sell price, or `std::nullopt` if that side has no orders.
- `qty_at` is the total quantity at a price, and `queue` lists the ids there in priority order. For a price with no orders, they return 0 and an empty vector.
- A call that returns `false` changes nothing.

Speed isn't the point here, so the simple containers are fine.

## Example

```cpp
MiniBook b;
b.add(1, Side::buy, 100, 5);
b.add(2, Side::buy, 100, 8);
b.replace(1, 100, 9);        // more quantity, so 1 goes behind 2
b.queue(Side::buy, 100);     // 2, 1
```
