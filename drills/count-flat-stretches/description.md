## Task

Given signed fills in time order, count the contiguous, non-empty stretches whose quantities add up to exactly `target`. With a target of 0, these are the periods over which the position came back to where it started.

```cpp
std::int64_t count_stretches(const std::vector<std::int64_t>& fills, std::int64_t target);
```

## Requirements

- Stretches that overlap count separately. Two stretches are different if they start or end at different fills.
- Up to 200,000 fills, each from -10^9 to 10^9. `target` is from -10^15 to 10^15.
- Aim for O(n) on average.

## Example

```cpp
count_stretches({3, -3, 3}, 0);   // 2: {3, -3} and {-3, 3}
count_stretches({3, -3, 3}, 3);   // 3: {3}, {3, -3, 3} and the last {3}
count_stretches({}, 0);           // 0
```
