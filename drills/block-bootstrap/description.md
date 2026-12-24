## Task

A backtest gives one Sharpe ratio. How different could it have been with other luck? Resample the days to find out. Nearby days are related, so resample **blocks** of consecutive days, which keep those links.

```python
def sharpe_interval(returns: np.ndarray, starts: np.ndarray, block: int, level: float) -> tuple[float, float]:
    """Returns (low, high)."""
```

The random numbers are drawn by the caller, so the result is fully determined. The caller does this:

```python
blocks = -(-len(returns) // block)    # rounded up
starts = rng.integers(0, len(returns), (resamples, blocks))
```

## Requirements

- `returns` holds `n` daily returns, as `float64`, without NaN. `starts` is an `int64` array.
- Each row of `starts` makes one resample. For each start `s` in the row, in order, take the days `s, s + 1, ..., s + block - 1`. After the last day, carry on from day 0. Join the blocks, and keep only the first `n` values.
- The **Sharpe ratio** of a resample is its mean over its sample standard deviation (which divides by `n - 1`), times `sqrt(252)`.
- `low` and `high` are the `(1 - level) / 2` and `(1 + level) / 2` quantiles of the resamples' Sharpe ratios, with `np.quantile`'s default interpolation. Return them as plain Python floats.
- Don't change the inputs.

## Constraints

- `n` is at least 2, `block` is from 1 to `n`, and `level` is between 0 and 1. No resample has a standard deviation of 0.
- The tests go up to 2,520 days and 1,000 resamples.

## Example

```python
returns = np.array([0.01, 0.02, -0.01, 0.03, 0.00])
starts = np.array([[0, 1, 2],
                   [3, 0, 4],
                   [2, 2, 2]])
sharpe_interval(returns, starts, block=2, level=0.5)    # (5.3139, 10.4453)
```

The first resample is days 0, 1, 1, 2, 2, and the last day of its third block is cut off. The second is days 3, 4, 0, 1, 4. The three Sharpe ratios are 6.2804, 14.6102 and 4.3474. That's only to show the steps: a real run would have 1,000 or more.
