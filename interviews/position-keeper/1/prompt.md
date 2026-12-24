Every time one of the desk's orders trades, the exchange sends a fill. Write a class that adds them up.

```cpp
enum class Side { Buy, Sell };

struct Fill {
    std::uint64_t id;
    std::string symbol;
    Side side;
    std::int64_t quantity;  // more than 0
    std::int64_t price;     // in ticks
};

class Positions {
public:
    void apply(const Fill& fill);
    std::int64_t position(std::string_view symbol) const;
    std::int64_t pnl(std::string_view symbol, std::int64_t mark) const;
};
```

- `position` is the quantity bought minus the quantity sold. It's negative if the desk is short.
- `pnl` is the total profit or loss in ticks since the start, if whatever is held now were closed at the price `mark`. There are no fees.
- For a symbol that has never traded, both are 0.

All the results fit in 64 bits, there's one thread, and there are a few thousand symbols.

```cpp
Positions p;
p.apply({1, "VOD", Side::Buy, 100, 50});
p.apply({2, "VOD", Side::Sell, 40, 53});
p.position("VOD");   // 60
p.pnl("VOD", 52);    // 240: 40 * 3 made on what was sold, and 60 * 2 on what's left
```
