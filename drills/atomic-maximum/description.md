## Task

Several threads record the largest latency any of them has seen. Write the update:

```cpp
// Raises `target` to `value` if value is larger. Returns the value it held before.
std::int64_t fetch_max(std::atomic<std::int64_t>& target, std::int64_t value);
```

## Requirements

- `target` never goes down, and no larger value is ever lost, whatever the other threads do.
- It returns the value that `target` held immediately before this call took effect. If nothing was changed, that's the current value.
- If `value` isn't larger, it doesn't write to `target`.
- No other data is published through `target`, so use relaxed ordering.

## Example

```cpp
std::atomic<std::int64_t> max{10};
fetch_max(max, 25);   // returns 10, max is 25
fetch_max(max, 7);    // returns 25, max is still 25
```
