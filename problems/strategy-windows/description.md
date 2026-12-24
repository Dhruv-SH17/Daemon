## Prerequisites

**What you should already know**

- Sorting with a custom comparison
- Binary search for the first element that satisfies a condition

**What to study first**

- In Daemon: the lessons on [heaps and intervals](/learn/heaps-and-intervals), [binary search](/learn/binary-search) and [dynamic programming](/learn/dynamic-programming)

## Task

One pool of capital can run a single strategy at a time. Each window has a start, an end and an expected profit. Choose the windows that give the highest total profit.

```cpp
struct Window {
    std::int64_t start;
    std::int64_t end;
    std::int64_t profit;
};

struct Plan {
    std::int64_t profit;
    std::vector<std::size_t> chosen;  // indices into the input, in time order
};

Plan best_plan(const std::vector<Window>& windows, std::int64_t gap);
```

## Requirements

- After a window ends, the capital needs `gap` time units to settle. The next chosen window must have `start >= previous end + gap`. With a gap of 0, one window can start exactly when another ends.
- `profit` is the highest total possible, and `chosen` is a set of windows that gives it. If several sets do, any of them is accepted.
- With no windows, return `{0, {}}`.
- O(n log n) time.

## Constraints

- Up to 200,000 windows, in no particular order.
- 0 <= start < end <= 10^18, and 0 <= gap <= 10^18.
- Profits are from 1 to 10^12.

## Example

```cpp
best_plan({{0, 10, 50}, {5, 15, 80}, {15, 20, 40}}, 0);  // profit 120, chosen {1, 2}
best_plan({{0, 10, 50}, {5, 15, 80}, {15, 20, 40}}, 5);  // profit 90, chosen {0, 2}
```

## Why this matters

It combines three patterns that coding screens like: sorting intervals, binary search, and a dynamic programme whose choice you must reconstruct. It's also a good test of whether you can tell when a greedy choice stops working.
