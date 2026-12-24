## Task

Write two functions that turn one source of randomness into another.

```cpp
template <class Flip>
bool fair_flip(Flip&& biased);

template <class Flip>
int fair_roll(Flip&& fair, int sides);
```

- `biased()` returns `true` with some probability `p` that you don't know, strictly between 0 and 1. `fair_flip` returns `true` with probability exactly 1/2.
- `fair()` returns `true` with probability 1/2. `fair_roll` returns a whole number from 1 to `sides`, each exactly equally likely. `sides` is at least 1.

All flips are independent.

## Requirements

- `fair_flip` uses at most `1 / (p × (1 - p))` flips on average.
- `fair_roll` uses at most `2k` flips on average, where `2^k` is the smallest power of two that is at least `sides`. (This isn't tested for `sides = 1`.)
- There's no limit on the flips in a single call, as long as the average is met.

The tests follow every sequence of flips up to a certain length, and add up the exact probabilities.

## Example

With a coin that lands `true` 30% of the time, `fair_flip` returns `true` half the time, using at most 4.77 flips on average.
