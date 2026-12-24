## Task

A cache can hold state for `k` symbols at a time. Given the symbol ID of each message in order, return the length of the longest contiguous stretch that contains at most `k` different symbols.

```cpp
std::size_t longest_stretch(const std::vector<int>& symbols, std::size_t k);
```

## Requirements

- `k` can be 0, in which case the answer is 0.
- Up to 200,000 messages. A symbol ID can be any `int`.
- Aim for O(n) on average.

## Example

```cpp
longest_stretch({1, 2, 1, 3, 3, 1, 4}, 2);  // 4: {1, 3, 3, 1}
```
