## Task

`depth[i]` is the size available at the best price during second `i`. You want to quote a constant size over some unbroken period, never more than what was available. Return the largest possible value of size times number of seconds.

```cpp
std::int64_t best_steady(const std::vector<std::int64_t>& depth);
```

## Requirements

- Depths are from 0 to 10^12, for up to 200,000 seconds.
- Return 0 for an empty list.
- O(n).

## Example

```cpp
best_steady({2, 1, 5, 6, 2, 3});  // 10: size 5 for 2 seconds
best_steady({2, 2, 2});           // 6
```
