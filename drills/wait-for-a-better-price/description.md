## Task

For each tick, return how many ticks later the price is first **strictly higher**, or 0 if it never is.

```cpp
std::vector<std::size_t> ticks_until_higher(const std::vector<std::int64_t>& prices);
```

## Requirements

- An equal price isn't higher.
- O(n), for up to 200,000 prices. Prices can be negative.

## Example

```cpp
ticks_until_higher({50, 48, 48, 49, 51, 40});  // {4, 2, 1, 1, 0, 0}
```
