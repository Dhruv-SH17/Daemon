## Task

Trades arrive one at a time, and you don't know how many there will be. Keep a random sample of `k` of them.

```cpp
template <class T>
class Reservoir {
public:
    Reservoir(std::size_t k, std::function<std::size_t(std::size_t)> below);
    void add(T item);
    const std::vector<T>& sample() const;
};
```

`below(n)` returns a random whole number from 0 to `n - 1`, all equally likely, for any `n >= 1`.

## Requirements

- After `n` calls to `add`, with `n >= k`, every set of `k` of the `n` items is equally likely to be the sample. This must hold after **every** call, not only at the end.
- With fewer than `k` items so far, the sample is all of them.
- The items in `sample()` may be in any order.
- `add` takes constant time and calls `below` at most once. Never store more than `k` items, apart from the argument of `add`.
- `k` is at least 1. `T` may be a type that can only be moved.

## Example

With `k = 2`, after adding A, B and C, the sample is AB, AC or BC, each with probability 1/3.
