## Task

Find the exact distribution of the total of several fair dice.

```cpp
std::vector<double> sum_distribution(int dice, int sides);
double chance_at_least(int dice, int sides, int total);
```

- `sum_distribution` returns a vector of size `dice * sides + 1`, where element `s` is the probability that the total is exactly `s`. The faces are numbered 1 to `sides`.
- `chance_at_least` returns the probability that the total is `total` or more.

## Requirements

- `dice >= 0` and `sides >= 1`. The total of no dice is 0, with probability 1.
- `total` can be any `int`, including negative numbers and totals that can't be reached.
- Results must be within 1e-12, for up to 200 dice with 20 sides. Listing all the outcomes is far too slow.

## Example

```cpp
sum_distribution(2, 6)[7];    // 6/36 = 0.1667
sum_distribution(2, 6)[1];    // 0
chance_at_least(2, 6, 10);    // 6/36
```
