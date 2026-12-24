## Task

After an outage, several queues have a backlog. In each tick you may serve **one** queue, processing up to `rate` messages from it. Any unused capacity in that tick is lost. Return the lowest whole rate that clears every queue within `ticks` ticks.

```cpp
std::int64_t slowest_rate(const std::vector<std::int64_t>& backlog, std::int64_t ticks);
```

## Requirements

- There are 1 to 50,000 queues, each with 1 to 10^12 messages.
- `ticks` is at least the number of queues, so there's always an answer, and at most 10^15.
- Don't use floating point.

## Example

```cpp
slowest_rate({3, 6, 7, 11}, 8);  // 4: the queues take 1 + 2 + 2 + 3 ticks
slowest_rate({10}, 3);           // 4
```
