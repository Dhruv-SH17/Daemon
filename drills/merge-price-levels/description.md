## Task

Two venues each send their bids, best (highest) price first. Build one combined ladder.

```cpp
struct Level {
    std::int64_t price;
    std::int64_t qty;
    bool operator==(const Level&) const = default;
};

std::vector<Level> merge_bids(const std::vector<Level>& a, const std::vector<Level>& b);
```

## Requirements

- Each input is sorted by price, strictly decreasing. So is the result.
- Where both venues have the same price, the result has one level with the sum of the quantities.
- Up to 200,000 levels each. Use O(a + b) time: don't join them and sort.

## Example

```cpp
merge_bids({{101, 5}, {99, 2}}, {{100, 1}, {99, 4}});  // {{101, 5}, {100, 1}, {99, 6}}
```
