## Task

This class works in a single-threaded program. Now several threads call `record` while another calls `summary`. **Find and fix every race.**

```cpp
struct Summary {
    std::int64_t count = 0;
    std::int64_t total = 0;
    std::int64_t max = 0;
};

class LatencyStats {
public:
    void record(std::int64_t ns) {
        ++data_.count;
        data_.total += ns;
        if (ns > data_.max) data_.max = ns;
    }
    Summary summary() const { return data_; }

private:
    Summary data_;
};
```

## Requirements

- Any number of threads may call either function at any time.
- No update is lost.
- A `Summary` is a **consistent** picture. Its three fields describe the same set of `record` calls.
- Keep the interface. `summary` stays `const`. Latencies are never negative.

## Example

```cpp
LatencyStats s;
s.record(300);
s.record(500);
s.summary();   // count 2, total 800, max 500
```
