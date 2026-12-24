## Prerequisites

- Arrays, masks and cumulative sums: [NumPy for market data](/learn/numpy-for-market-data)
- Why subtracting two nearly equal numbers loses accuracy. [Running Statistics](/problems/running-stats) covers it in C++

## Task

Compute the mean and variance of the latest `window` values at every position of a series. Some values are missing, and are marked by NaN.

```python
def rolling_stats(x: np.ndarray, window: int, min_count: int) -> tuple[np.ndarray, np.ndarray]:
    """Returns (mean, variance), each the same length as x."""
```

## Requirements

- The window at position `i` is the values at positions `i - window + 1` to `i`. Near the start it's cut short, and begins at position 0.
- NaN values are left out. They still take up a place in the window.
- The mean at `i` is NaN if the window has fewer than `min_count` values that aren't NaN.
- The variance is the **sample variance**, which divides by the count minus 1. It's NaN wherever the mean is, and also if there are fewer than 2 values. It's never negative.
- Both results are new `float64` arrays. Don't change `x`.
- **Accuracy:** the tests use up to 5,000 values around 1,000,000, all within 100 of each other. Both results must be within 1e-6.
- **Speed:** the time mustn't grow with `window`. A test has 300,000 values and a window of 20,000.

## Constraints

- `x` is a one-dimensional `float64` array, and may be empty. It has no infinities.
- `window` and `min_count` are at least 1. Either can be larger than the array.
- Use NumPy only.

## Example

```python
x = np.array([1.0, 2.0, np.nan, 4.0])
mean, variance = rolling_stats(x, window=3, min_count=2)
# mean:     nan, 1.5, 1.5, 3.0
# variance: nan, 0.5, 0.5, 2.0
```

At position 3, the window holds 2, NaN and 4.

## Why this matters

Rolling means and volatilities are behind most simple signals, z-scores and risk reports. In research code they're run over years of ticks and hundreds of parameters, so the difference between a second and an hour decides how many ideas you can test.

"Do it without a loop" is a common follow-up in Python rounds. The version with cumulative sums is quick to find, but it gives nonsense on real prices unless you think about rounding.
