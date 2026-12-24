## Task

You know the price at every tick. You can hold at most one unit, and you may buy and sell as often as you like. Each completed round trip (one buy and one sell) costs `fee`. Return the largest possible profit.

```cpp
std::int64_t best_profit(const std::vector<std::int64_t>& prices, std::int64_t fee);
```

## Requirements

- You start flat and must finish flat. No short selling.
- Doing nothing is allowed, so the answer is never negative.
- Up to 200,000 prices, from 0 to 10^12. `fee` is from 0 to 10^12.
- O(n) time and O(1) extra memory.

## Example

```cpp
best_profit({1, 3, 2, 8, 4, 9}, 2);  // 8: buy at 1, sell at 8, buy at 4, sell at 9
best_profit({5, 4, 3}, 0);           // 0
```
