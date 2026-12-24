## Task

A desk tracks how many shares it can still sell. Every function takes the lock, and there's no data race. Yet two threads sometimes both reserve the last shares. **Fix `reserve`, and add `move`.**

```cpp
class Inventory {
public:
    void add(const std::string& symbol, int qty);
    int available(const std::string& symbol) const;  // 0 for an unknown symbol

    bool reserve(const std::string& symbol, int qty) {
        if (available(symbol) < qty) return false;
        add(symbol, -qty);
        return true;
    }

    bool move(const std::string& from, const std::string& to, int qty);
    int total() const;  // across all symbols
};
```

## Requirements

- `reserve` takes `qty` from the symbol and returns `true`, or changes nothing and returns `false` when there isn't enough. Availability never goes below zero.
- `move` does the same, and adds `qty` to `to`. No other thread may see the total change while it runs. Moving to the same symbol changes nothing, but still needs enough shares.
- Any thread may call any function at any time. `qty` is at least 1.

## Example

```cpp
Inventory inv;
inv.add("AAPL", 100);
inv.reserve("AAPL", 70);         // true, 30 left
inv.reserve("AAPL", 70);         // false, still 30
inv.move("AAPL", "MSFT", 10);    // true
inv.available("MSFT");           // 10
```
