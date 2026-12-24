## Task

Venues are joined by one-way links with fixed latencies. Return the lowest latency from `source` to every venue.

```cpp
struct Link {
    int from;
    int to;
    std::int64_t latency;
};

std::vector<std::int64_t> fastest_from(int n, const std::vector<Link>& links, int source);
```

## Requirements

- Venues are numbered 0 to n - 1. `result[v]` is the lowest total latency to `v`, or -1 if it can't be reached. `result[source]` is 0.
- Latencies are from 0 to 10^12. There can be several links between the same two venues, and links from a venue to itself.
- O((n + links) log n), for up to 100,000 venues and 300,000 links.

## Example

```cpp
fastest_from(4, {{0, 1, 10}, {0, 2, 3}, {2, 1, 4}}, 0);  // {0, 7, 3, -1}
```
