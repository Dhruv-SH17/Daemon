## Task

When prices stay within a known range, a book can be two plain arrays with one entry per price. There's no searching at all. Write that book, tracking the total quantity at each price.

```cpp
enum class Side { buy, sell };

class TickArrayBook {
public:
    TickArrayBook(std::int64_t min_price, std::size_t levels);

    bool add(Side side, std::int64_t price, std::uint64_t qty);
    bool remove(Side side, std::int64_t price, std::uint64_t qty);

    std::optional<std::int64_t> best(Side side) const;
    std::uint64_t qty_at(Side side, std::int64_t price) const;
};
```

## Requirements

- The book covers the prices from `min_price` up to, but not including, `min_price + levels`. `min_price` may be negative, and `levels` is at least 1.
- `add` raises the quantity at a price. It returns `false`, and changes nothing, if the price is outside the range or `qty` is 0.
- `remove` lowers it. It returns `false`, and changes nothing, if the price is outside the range, `qty` is 0, or there's less than `qty` there.
- `best` is the highest buy price, or the lowest sell price, that has any quantity. It's `std::nullopt` if the side is empty.
- `qty_at` returns 0 for a price outside the range.
- `best`, `add` and `qty_at` take O(1) time. `remove` may scan, but only when it empties the best level.
- Nothing is allocated after construction. Prices and totals never come close to overflowing 64 bits.

## Example

```cpp
TickArrayBook book(1000, 100);  // prices 1000 to 1099
book.add(Side::buy, 1050, 10);
book.add(Side::buy, 1047, 5);
book.best(Side::buy);              // 1050
book.remove(Side::buy, 1050, 10);
book.best(Side::buy);              // 1047
book.add(Side::buy, 1100, 1);      // false: out of range
```
