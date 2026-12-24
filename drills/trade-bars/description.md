## Task

Turn a list of trades into **bars**: one summary for each interval of time, such as a minute. Charts and many strategies are built from these.

```cpp
struct Trade { std::int64_t t_ns; std::int64_t price; std::uint32_t qty; };

struct Bar {
    std::int64_t start_ns;
    std::int64_t open, high, low, close;  // first, highest, lowest and last price
    std::uint64_t volume;                 // total quantity
    double vwap;                          // volume-weighted average price
};

std::vector<Bar> make_bars(std::span<const Trade> trades, std::int64_t interval_ns);
```

## Requirements

- A bar covers the times from `start_ns` up to, but not including, `start_ns + interval_ns`. `start_ns` is a multiple of `interval_ns`.
- Return the bars in time order. Leave out an interval with no trades.
- The **VWAP** is the sum of price times quantity, divided by the total quantity. It must be within a relative error of 1e-12.
- Trades are in time order. Several may have the same time. Times and prices aren't negative, quantities are at least 1, and `interval_ns` is at least 1.
- The sum of price times quantity in a bar fits in a signed 64-bit integer.

## Example

With an interval of 10:

```text
trades (time, price, qty):  (3, 100, 10)  (7, 104, 30)  (10, 101, 5)  (35, 99, 1)
bars:  start 0:  open 100, high 104, low 100, close 104, volume 40, vwap 103
       start 10: open 101, high 101, low 101, close 101, volume 5,  vwap 101
       start 30: open 99,  high 99,  low 99,  close 99,  volume 1,  vwap 99
```
