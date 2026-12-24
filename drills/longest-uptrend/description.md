## Task

Pick ticks from a price series, in order but not necessarily next to each other, so that each price is strictly higher than the one before. Return the largest number you can pick.

```cpp
std::size_t longest_uptrend(const std::vector<std::int64_t>& prices);
```

## Requirements

- Equal prices don't count as rising.
- O(n log n), for up to 200,000 prices, which can be negative.

## Example

```cpp
longest_uptrend({10, 9, 2, 5, 3, 7, 101, 18});  // 4: such as 2, 3, 7, 18
longest_uptrend({7, 7, 7});                     // 1
```
