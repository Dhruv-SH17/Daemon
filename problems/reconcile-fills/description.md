## Prerequisites

- Joins, and what missing values do to a column's type: [pandas for market data](/learn/pandas-for-market-data)

## Task

At the end of each day, a trading firm compares its own record of its fills with the broker's. Find every difference, which is called a **break**.

```python
def reconcile(ours: pd.DataFrame, broker: pd.DataFrame, tolerance: float) -> pd.DataFrame:
```

Both tables have the same columns:

| Column | Type | Contents |
|---|---|---|
| `exec_id` | `str` | The exchange's id for the fill |
| `symbol` | `str` | |
| `side` | `int64` | 1 for a buy, -1 for a sell |
| `price` | `float64` | |
| `size` | `int64` | Number of shares |

## Requirements

**Pairing.** Each id should appear once, but a table can repeat one by mistake. Number the rows with the same id 0, 1, 2 and so on, in the order they appear in their table. A row of ours is paired with the broker's row that has the same id and the same number.

**Status.** Each pair, or row without a partner, has one status:

- `"missing"`: in our table only
- `"extra"`: in the broker's table only
- `"mismatch"`: in both, but at least one of `symbol`, `side`, `price` and `size` differs. Prices differ if they're **more than** `tolerance` apart. No test has a difference that's within rounding error of `tolerance`.

Leave out pairs that agree.

**Result.** A new DataFrame, sorted by `exec_id`, then `occurrence`, with the index 0, 1, 2 and so on. Its columns are, in this order:

| Column | Type | Contents |
|---|---|---|
| `exec_id` | `str` | |
| `occurrence` | `int64` | The row's number from the pairing |
| `status` | `str` | |
| `fields` | `str` | For a mismatch, the columns that differ, joined by commas in the order `symbol,side,price,size`. Otherwise an empty string |
| `cash` | `float64` | The broker's cash flow minus ours |

The cash flow of a fill is `-side * price * size`, as a buy costs money. It's 0 for a row that isn't there.

## Constraints

- Either table can be empty, or have any index. There are no missing values. Don't change them.
- There can be 200,000 rows in each.

## Example

| Table | exec_id | symbol | side | price | size |
|---|---|---|---|---|---|
| ours | E1 | ABC | 1 | 10.00 | 100 |
| ours | E2 | ABC | -1 | 10.50 | 100 |
| ours | E3 | XYZ | 1 | 20.00 | 50 |
| broker | E1 | ABC | 1 | 10.00 | 100 |
| broker | E2 | ABC | -1 | 10.40 | 80 |
| broker | E2 | ABC | -1 | 10.50 | 100 |

With `tolerance=0.001`:

| exec_id | occurrence | status | fields | cash |
|---|---|---|---|---|
| E2 | 0 | mismatch | price,size | -218.0 |
| E2 | 1 | extra | | 1050.0 |
| E3 | 0 | missing | | 1000.0 |

## Why this matters

If your records are wrong, so are your position, your risk and your profit, and every decision based on them. Firms check them against someone else's at least once a day, and trading may not start until each break is explained.

It's a popular exercise because it's short, realistic, and full of the ways that a join can go wrong.
