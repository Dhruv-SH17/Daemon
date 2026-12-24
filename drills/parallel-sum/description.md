## Task

Add up `f(0) + f(1) + ... + f(n - 1)` using several threads at once.

```cpp
template <class F>
std::int64_t parallel_sum(std::size_t n, unsigned threads, F f);
```

## Requirements

- Exactly `threads` threads share the work when `n >= threads`. The calling thread may be one of them. With fewer items than threads, some threads may have nothing to do.
- The threads run **at the same time**. No thread calls `f` more than `n / threads + 1` times.
- `f` is called once for each index, and returns a value that converts to `std::int64_t`.
- Every thread has finished when the function returns.
- No locks and no atomics. The threads shouldn't need them.

`threads` is at least 1. `f` doesn't throw, and can safely be called from several threads. The sum fits in 64 bits.

## Example

```cpp
std::vector<int> v = {5, 1, 4, 2};
parallel_sum(v.size(), 2, [&](std::size_t i) { return v[i]; });  // 12
```
