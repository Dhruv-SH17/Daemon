## Task

Return the notional (price times size) of the first few large trades in one symbol, as a **view**.

```cpp
struct Trade { std::string symbol; long price; int size; };

auto large_notionals(std::span<const Trade> trades, std::string_view symbol, int min_size, int n);
```

## Requirements

- The result is a range of `long`: `price * size` for the first `n` trades whose symbol is `symbol` and whose size is at least `min_size`, in order. If there are fewer than `n`, it has them all.
- It's lazy. Nothing is stored, so neither building it nor reading it allocates memory.
- It's used after your function has returned. The caller keeps the trades and the symbol's characters alive, but your parameters are gone by then.
- `n` is 0 or more.

## Example

```cpp
std::vector<Trade> t{{"AAPL", 10, 500}, {"MSFT", 20, 900}, {"AAPL", 11, 5}, {"AAPL", 12, 700}};
for (long x : large_notionals(t, "AAPL", 100, 2)) std::cout << x << ' ';   // 5000 8400
```
