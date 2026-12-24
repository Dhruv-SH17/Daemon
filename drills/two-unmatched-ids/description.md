## Task

Each order ID should appear exactly twice: once in your log and once in the exchange's. The two logs have been joined and shuffled. Exactly two IDs appear only once. Find them.

```cpp
std::pair<std::uint64_t, std::uint64_t> unmatched(const std::vector<std::uint64_t>& ids);
```

## Requirements

- Return the smaller ID first.
- An ID can be any 64-bit value, including 0.
- O(n) time and O(1) extra memory. No containers and no sorting.

## Example

```cpp
unmatched({5, 9, 5, 3, 7, 7});  // {3, 9}
```
