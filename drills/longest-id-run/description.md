## Task

Given order IDs in no particular order, return the length of the longest run of consecutive IDs, such as 7, 8, 9.

```cpp
std::size_t longest_run(const std::vector<std::uint64_t>& ids);
```

## Requirements

- IDs can repeat. A repeat doesn't make a run longer or break it.
- An ID can be any 64-bit value, including 0 and the largest. Runs don't wrap round: the largest value isn't followed by 0.
- Return 0 for an empty list.
- Up to 200,000 IDs. Use expected O(n) time. `std::sort`, `std::set` and `std::map` aren't allowed.

## Example

```cpp
longest_run({9, 4, 7, 8, 100, 8});  // 3: 7, 8, 9
```
