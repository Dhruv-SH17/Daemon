## Task

Report the percentiles of a set of latencies, using the **nearest-rank** definition: the p-th percentile is the smallest sample such that at least p of all the samples are less than or equal to it.

```cpp
struct LatencySummary {
    std::int64_t p50, p99, p999, max;
};

std::int64_t percentile(const std::vector<std::int64_t>& sorted, int permille);
LatencySummary summarise(std::vector<std::int64_t> samples);
```

## Requirements

- `permille` is in thousandths, from 0 to 1000: 500 is the median and 999 is p99.9. For 0, return the smallest sample.
- `percentile` takes samples that are already sorted. `summarise` takes them in any order.
- The result is always one of the samples. Never interpolate.
- Both throw `std::invalid_argument` if there are no samples.
- The result must be exact for every `permille` and any number of samples up to 10 million.

## Example

```cpp
percentile({10, 20, 30, 40}, 500);   // 20: two of the four samples are <= 20
percentile({10, 20, 30, 40}, 501);   // 30
summarise({5, 1, 900, 2});           // p50 = 2, p99 = 900, p999 = 900, max = 900
```
