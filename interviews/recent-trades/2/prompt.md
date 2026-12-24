The strategy also wants to spot breakouts, so it needs the highest and lowest price over the same window:

```cpp
std::optional<std::int64_t> high(std::int64_t now);
std::optional<std::int64_t> low(std::int64_t now);
```

- They cover the same trades as `vwap`, and return `std::nullopt` when there are none.
- All three are called after every trade, and there can now be **100,000 trades in the window**. None of them may look at every trade each time.
- `now` never goes down, across calls to all four functions.
