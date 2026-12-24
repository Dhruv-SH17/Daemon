## Prerequisites

**What you should already know**

- Dijkstra's algorithm with a `std::priority_queue`, including how to skip stale entries
- Why it needs weights that aren't negative

**What to study first**

- In Daemon: the lesson on [graphs](/learn/graphs), and its drill on the fastest routes from one venue

## Task

Data centres are joined by leased links. A microwave link is quick but expensive, and fibre is slower but cheap. Find the fastest route between two sites that stays within a monthly budget.

```cpp
struct Link {
    int from;
    int to;
    std::int64_t latency;
    int fee;
};

struct Route {
    std::int64_t latency;
    int fee;
    bool operator==(const Route&) const = default;
};

std::optional<Route> best_route(int n, const std::vector<Link>& links, int source, int target, int budget);
```

## Requirements

- A route's latency and fee are the sums over its links. If a route used a link twice, it would pay twice.
- Return the lowest latency among routes whose total fee is at most `budget`. If several routes have that latency, return the lowest fee among them.
- Return `std::nullopt` if no route fits the budget.
- If `source` and `target` are the same, the answer is `{0, 0}`.
- Links are one-way.
- Aim for O(links x budget x log) time or better.

## Constraints

- 1 to 1,000 sites, numbered from 0, and up to 10,000 links. There can be several links between the same two sites.
- `budget` is from 0 to 200.
- Latencies are from 0 to 10^12, and fees from 0 to 10^9. Both can be 0.

## Example

```cpp
const std::vector<Link> links = {{0, 1, 4, 80}, {0, 1, 9, 10}, {1, 2, 5, 60}};
best_route(3, links, 0, 2, 200);  // {9, 140}
best_route(3, links, 0, 2, 100);  // {14, 70}: the fast first link no longer fits
best_route(3, links, 0, 2, 50);   // nullopt
```

## Why this matters

Many hard graph questions are ordinary shortest paths on a **larger graph**, where a node also carries some extra state: fuel left, stops used, or a coupon already spent. Knowing how to choose that state, and how to throw away states that can't win, is what separates a memorised Dijkstra from an understood one.
