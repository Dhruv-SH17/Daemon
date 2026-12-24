## Task

A colleague's backtest buys after unusual falls and sells after unusual rises. Its results are far too good, because it uses information from the future in more than one place. The starter has their code. Find each problem, and fix it.

```python
def backtest(bars: pd.DataFrame, lookback: int, cost_bps: float) -> pd.DataFrame:
```

`bars` has one row for each trading day, with a sorted, unique `DatetimeIndex` and the `float64` columns `open` and `close`. NaN in `close` means that the close is missing. `open` is never missing.

## Requirements

The fixed code must do this for each day `t`:

1. **Close.** If it's missing, use the latest close before it. If there isn't one, it stays missing.
2. **Signal**, known after the close of day `t`. Take the last `lookback` closes, up to and including day `t`, and find their mean and sample standard deviation (`ddof=1`). `z` is the distance of day `t`'s close from that mean, in standard deviations. `signal` is -1 if `z > 1`, 1 if `z < -1`, and otherwise 0. It's also 0 if any of those closes is missing, or if there are fewer than `lookback` of them.
3. **Position.** The signal from the close of day `t` can only be traded at the next open. So `position` on day `t` is held from the open of day `t` to the open of day `t + 1`, and is the signal of day `t - 1`. The first day's is 0.
4. **Gross return.** `position` times the return from the open of day `t` to the next open. It's 0 on the last day, when the next open isn't known.
5. **Cost.** The absolute change in `position` from the day before, times `cost_bps / 10,000`.
6. **Net return.** Gross minus cost.

Return a DataFrame with the same index as `bars`, and the `float64` columns `signal`, `position`, `gross`, `cost` and `net`, in that order. `lookback` is at least 3. `bars` may be empty. Don't change it.

## Example

With `lookback=3` and `cost_bps=10`:

| Day | open | close | signal | position | gross | cost |
|---|---|---|---|---|---|---|
| 1 | 100 | 100 | 0 | 0 | 0 | 0 |
| 2 | 100 | 101 | 0 | 0 | 0 | 0 |
| 3 | 102 | 104 | -1 | 0 | 0 | 0 |
| 4 | 104 | 103 | 0 | -1 | 0.009615 | 0.001 |
| 5 | 103 | 98 | 1 | 0 | 0 | 0.001 |
| 6 | 99 | 99 | 0 | 1 | 0 | 0.001 |

On day 3, the closes are 100, 101 and 104. The mean is 101.67 and the standard deviation 2.08, so `z = 1.12`. The short position starts at the open of day 4.
