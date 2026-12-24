## Task

Storing every latency costs memory and time. Write a histogram that counts values in buckets whose width grows with the value, so that the **relative** error stays small everywhere.

```cpp
class LatencyHistogram {
public:
    void record(std::uint64_t value);
    std::uint64_t count() const;
    std::uint64_t percentile(int permille) const;
    void merge(const LatencyHistogram& other);
};
```

## Requirements

- Values from 0 to 31 each have their own bucket.
- Above that, each range from `2^k` up to, but not including, `2^(k+1)` is split into **32 buckets of equal width**. Every `std::uint64_t` can be recorded.
- `percentile` uses nearest rank: find the bucket that holds sample number `ceil(count * permille / 1000)`, counting from 1, and return the **largest value that belongs to that bucket**. `permille` is from 1 to 1000. Return 0 if nothing has been recorded.
- `merge` adds the other histogram's counts to this one.
- No function allocates memory. `record` takes constant time, with no loop.
- The total count stays below 2^50.

## Example

```cpp
LatencyHistogram h;
h.record(7);
h.record(100);           // the bucket for 100 and 101
h.percentile(500);       // 7
h.percentile(1000);      // 101
```

Between 64 and 127, each bucket is 2 wide.
