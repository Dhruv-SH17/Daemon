## Task

Write the first check that anyone runs on a new series of returns: does it remember its own past?

```python
def autocorrelations(x: np.ndarray, max_lag: int) -> np.ndarray:
def significant_lags(x: np.ndarray, max_lag: int) -> list[int]:
```

## Requirements

- `autocorrelations` returns a `float64` array of length `max_lag`, for lags 1, 2, ..., `max_lag`. With `m` as the mean of all `n` values, the autocorrelation at lag `k` is:

  ```text
  sum over t from k to n-1 of (x[t] - m) * (x[t-k] - m)
  -----------------------------------------------------
  sum over all t of (x[t] - m)²
  ```

  Don't rescale the top for having fewer terms.
- If every value is the same, return NaN for every lag.
- `significant_lags` returns the lags, in increasing order as plain `int`s, whose autocorrelation is above `2 / sqrt(n)` or below `-2 / sqrt(n)`. NaN is never significant.
- `x` holds `int64` or `float64` values, none missing. `1 <= max_lag < n`. Don't change `x`.

## Example

```python
x = np.array([1, -1, 1, -1, 1, -1, 1, -1])
autocorrelations(x, 3)    # [-0.875, 0.75, -0.625]
significant_lags(x, 3)    # [1, 2], because the band is 2 / sqrt(8) = 0.707
```
