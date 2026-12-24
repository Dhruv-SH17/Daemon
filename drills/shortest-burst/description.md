## Task

This function should return the smallest number of consecutive messages whose sizes add up to at least `target` bytes. It compiles, but it gives wrong answers. The starter code has the full listing. Fix it.

```cpp
std::size_t shortest_burst(const std::vector<std::int64_t>& sizes, std::int64_t target);
```

## Requirements

- Return 0 if no stretch reaches the target.
- Sizes are from 0 to 10^9, and there are up to 200,000 of them. `target` is from 1 to 10^15.
- Keep it O(n).

## Example

```cpp
shortest_burst({2, 3, 1, 2, 4, 3}, 7);  // 2: {4, 3}
shortest_burst({1, 1, 1, 9}, 9);        // 1: {9}
shortest_burst({1, 1}, 5);              // 0
```
