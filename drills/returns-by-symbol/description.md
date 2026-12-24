## Task

A table has the prices of many symbols mixed together. Give each row the return since the same symbol's previous price.

```python
def add_returns(df: pd.DataFrame) -> pd.DataFrame:
```

`df` has the columns `time` (`datetime64[ns]`), `symbol` (`str`) and `price` (`float64`, above 0, never missing).

## Requirements

- Return a new DataFrame with the same rows, order, index and columns as `df`, plus a last column `ret` (`float64`).
- `ret` is `price / previous - 1`, where `previous` is the price in the row just before it in time, for the same symbol. For a symbol's first row, it's NaN.
- `df` isn't sorted by time. Rows of a symbol with equal times are in the order they appear.
- The index can be anything, including repeated values.
- `df` may be empty. Don't change it.

## Example

| time | symbol | price | ret |
|---|---|---|---|
| 10:02 | A | 11.0 | 0.10 |
| 10:01 | B | 50.0 | NaN |
| 10:01 | A | 10.0 | NaN |
| 10:03 | B | 49.0 | -0.02 |
