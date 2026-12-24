## Task

Shuffle a vector in place.

```cpp
template <class T, class Below>
void shuffle_in_place(std::vector<T>& v, Below&& below);
```

`below(n)` returns a random whole number from 0 to `n - 1`, all equally likely, for any `n >= 1`. It takes and returns `std::size_t`, and is your only source of randomness.

## Requirements

- Every order of the elements is **exactly** equally likely.
- Run in linear time, call `below` at most `v.size()` times, and don't allocate memory.
- `T` may be a type that can only be moved.
- Don't use `std::shuffle`, `std::random_shuffle` or `std::sample`.

The tests try every sequence of results that `below` could give, and add up the exact probability of each order. Any correct method passes.

## Example

For `{1, 2, 3}`, each of the 6 orders must come up with probability 1/6.
