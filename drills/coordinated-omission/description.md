## Task

A load test should send a request every `interval` nanoseconds. It uses one connection and waits for each reply, so when the server stalls, the test stops sending. The requests that would have suffered most are never sent, or are timed from the wrong moment.

Write both of the usual corrections.

```cpp
// Latency of each request, measured from when it was due.
std::vector<std::int64_t> from_schedule(const std::vector<std::int64_t>& service_ns, std::int64_t interval);

// Adds the samples that a stall hid, when only the measured latencies are left.
std::vector<std::int64_t> backfill(const std::vector<std::int64_t>& measured_ns, std::int64_t interval);
```

## Requirements

- In `from_schedule`, request `i` is **due** at `i * interval`. It starts when it's due or when the previous request finishes, whichever is later, and then takes `service_ns[i]`. Its latency is its finish time minus its due time.
- In `backfill`, keep each sample `x`. Straight after it, add `x - interval`, `x - 2 * interval` and so on, for as long as the value is **at least** `interval`.
- `interval` is above 0 for `from_schedule`. For `backfill`, an `interval` of 0 or less means no correction: return the samples unchanged.

## Example

```cpp
from_schedule({1, 35, 1, 1, 1}, 10);   // {1, 35, 26, 17, 8}
backfill({1, 35, 1}, 10);              // {1, 35, 25, 15, 1}
```

In the first line, the raw figures suggest that one request in five was slow. In fact, four of the five were.
