A strategy compares each trade with the recent average price. Write the class that keeps that average, weighted by quantity. This is known as the VWAP.

```cpp
class RecentTrades {
public:
    explicit RecentTrades(std::int64_t window);  // in milliseconds, more than 0
    void add(std::int64_t time, std::int64_t price, std::int64_t quantity);
    std::optional<double> vwap(std::int64_t now);
};
```

- `vwap` returns the sum of price times quantity, divided by the sum of the quantities, over the trades in the window. If there are none, it returns `std::nullopt`.
- A trade counts while `now - time < window`. A trade exactly `window` old doesn't.
- Times are never negative and never go down, across calls to both functions. Several trades can have the same time.
- Quantities are more than 0. Prices are in ticks and can be negative. The sums fit in 64 bits.
- `vwap` is called after every trade, with thousands of trades in the window, so it can't add them all up each time.

```cpp
RecentTrades t(1000);
t.add(0, 100, 10);
t.add(400, 103, 20);
t.vwap(500);    // 102
t.vwap(1000);   // 103: the first trade is too old
t.vwap(1400);   // nullopt
```
