## Prerequisites

- As-of joins and reshaping: [pandas for market data](/learn/pandas-for-market-data)
- Matrix products and masks: [NumPy for market data](/learn/numpy-for-market-data)

## Task

Different symbols trade at different times, so their ticks can't be compared directly. Sample them all on one grid of times, then compute the correlation of their returns.

```python
def correlations(ticks: pd.DataFrame, grid: pd.DatetimeIndex,
                 max_age: pd.Timedelta, min_overlap: int) -> pd.DataFrame:
```

`ticks` has the columns `time` (`datetime64[ns]`), `symbol` (`str`) and `price` (`float64`, above 0). `grid` is also `datetime64[ns]`, and is sorted, without repeated times.

## Requirements

1. **Prices.** The price of a symbol at a grid time is its latest tick **at or before** that time. If several ticks have that time, use the one that comes last in `ticks`. If the latest tick is more than `max_age` old, the price is missing. Exactly `max_age` is still fine.
2. **Returns.** The return at a grid time is `log(price now / price at the grid time before)`. It's missing if either price is, and at the first grid time.
3. **Correlations.** For each pair of symbols, use only the grid times where **both** have a return. Both means and both variances come from those times alone. The result is the usual (Pearson) correlation.
4. A pair's correlation is NaN if there are fewer than `min_overlap` such times, or if either symbol's returns over them have no variance. In the tests, that only happens when all of those returns are 0.

Return a `float64` DataFrame with a row and a column for each symbol in `ticks`, both in sorted order. The index and the columns have no name. Symbols without any returns still have their row and column. The diagonal follows the same rules, so it's 1 or NaN. All values are from -1 to 1.

## Constraints

- `ticks` isn't sorted, can have any index, and can be empty. Then return a DataFrame with no rows and no columns. Don't change it.
- `grid` can be empty.
- `min_overlap` is at least 3.
- The tests have up to 300 symbols, 2,000 grid times and 600,000 ticks.
- Results must be within 1e-9.

## Example

A grid from 09:30 to 09:34, each minute, with a `max_age` of 90 seconds and a `min_overlap` of 3. This table shows the sampled prices:

| Time | A | B | C |
|---|---|---|---|
| 09:30 | 100 | 50 | 10 |
| 09:31 | 101 | 51 | |
| 09:32 | 100 | 50 | |
| 09:33 | 102 | 52 | 11 |
| 09:34 | 101 | 51 | 12 |

A and B have 4 returns in common, and a correlation of nearly 1. C has only one return, at 09:34, so its row and column are NaN, and so is its place on the diagonal.

## Why this matters

Correlations decide hedges, portfolio weights and risk limits. With tick data, the way you handle time can matter more than the formula. Stale prices give returns of 0 that never happened, and pull every correlation towards 0. Dropping each time when *any* symbol is missing can leave you with no data at all.
