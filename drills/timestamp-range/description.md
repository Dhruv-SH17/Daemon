## Task

A log has sorted timestamps, possibly with repeats. Return the half-open range of indices `[first, last)` whose timestamps `t` satisfy `from <= t < to`.

```cpp
std::pair<std::size_t, std::size_t>
time_range(const std::vector<std::int64_t>& ts, std::int64_t from, std::int64_t to);
```

## Requirements

- `from <= to`.
- `first` is the index of the first timestamp at or after `from`, and `last` that of the first at or after `to`. Either is `ts.size()` if there's none. So the range can be empty, with `first == last`.
- O(log n) per call, with up to 1,000,000 timestamps.
- Write the search yourself. The standard searches (`lower_bound`, `upper_bound`, `equal_range`, `partition_point`, `binary_search`) aren't allowed.

## Example

```cpp
time_range({10, 20, 20, 30}, 20, 30);  // {1, 3}
time_range({10, 20, 20, 30}, 21, 25);  // {3, 3}
time_range({10, 20, 20, 30}, 31, 99);  // {4, 4}
```
