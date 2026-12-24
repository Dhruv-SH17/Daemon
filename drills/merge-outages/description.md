## Task

Several monitors report outages, in any order, and the reports overlap. Return the periods when at least one outage was reported.

```cpp
struct Interval {
    std::int64_t start;
    std::int64_t end;
    bool operator==(const Interval&) const = default;
};

std::vector<Interval> merge_outages(std::vector<Interval> reports);
```

## Requirements

- Each interval is half-open, `[start, end)`, with `start < end`.
- Intervals that overlap **or touch** are merged: `[1, 3)` and `[3, 5)` become `[1, 5)`.
- The result is sorted, and no two of its intervals overlap or touch.
- O(n log n), for up to 200,000 reports.

## Example

```cpp
merge_outages({{5, 8}, {1, 3}, {2, 4}, {8, 9}});  // {{1, 4}, {5, 9}}
```
