## Task

There are `n` orders and `n` venues. `cost[i][v]` is the cost of sending order `i` to venue `v`. Send each order to a different venue, and return the lowest possible total cost.

```cpp
std::int64_t cheapest(const std::vector<std::vector<std::int64_t>>& cost);
```

## Requirements

- `n` is from 0 to 16, and the table is square. Return 0 if `n` is 0.
- Costs are from -10^12 to 10^12. A negative cost is a rebate.
- Aim for O(2^n x n) time.

## Example

```cpp
cheapest({{4, 1, 3},
          {2, 0, 5},
          {3, 2, 2}});  // 5: 1 + 2 + 2
```
