## Task

Buys are positive quantities and sells are negative. Find the first trade that exactly offsets an earlier one, meaning that their quantities add up to zero.

```cpp
std::optional<std::pair<std::size_t, std::size_t>>
first_offset(const std::vector<std::int64_t>& qty);
```

## Requirements

- Return `{i, j}` with `i < j` and `qty[i] + qty[j] == 0`. Choose the smallest `j`. If several `i` match it, choose the largest, which is the most recent trade.
- Return `std::nullopt` if no trade offsets an earlier one.
- A trade can't offset itself. Two trades of quantity 0 do offset each other.
- Up to 200,000 trades, with quantities from -10^12 to 10^12. Aim for O(n) on average.

## Example

```cpp
first_offset({100, 50, -20, -50, -100});  // {1, 3}
first_offset({100, 50});                  // nullopt
first_offset({0, 7});                     // nullopt
```
