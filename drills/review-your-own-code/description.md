## Task

The starter is a first draft, written quickly in an interview. It turns trades into **bars**: the open, high, low, close and volume for each interval of time. It compiles, it looks sensible, and it has **four bugs**.

Find them **without pressing Run**. Trace the code on paper with the example, then with the smallest inputs you can think of. Fix everything you find, and only then run it. Count how many you missed.

```cpp
struct Trade { std::int64_t time; std::int64_t price; std::int64_t quantity; };
struct Bar { std::int64_t start, open, high, low, close, volume; };

std::vector<Bar> make_bars(const std::vector<Trade>& trades, std::int64_t width);
```

## Requirements

- Bars start at multiples of `width`. A bar covers times from `start` up to, but **not including**, `start + width`.
- Trades are sorted by time. Times are never negative, prices and quantities are above 0, and `width` is above 0.
- Return bars in order of time. Leave out intervals with no trades.

## Example

```cpp
make_bars({{1, 100, 5}, {7, 103, 2}, {9, 99, 1}, {23, 101, 4}}, 10);
// {start 0,  open 100, high 103, low 99,  close 99,  volume 8}
// {start 20, open 101, high 101, low 101, close 101, volume 4}
```
