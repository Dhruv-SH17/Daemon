## Prerequisites

- `merge_asof`, `groupby` and `transform`: [pandas for market data](/learn/pandas-for-market-data)
- Cumulative products: [NumPy for market data](/learn/numpy-for-market-data)

## Task

In a 2-for-1 **split**, each share becomes two, each worth half as much. When a company pays a **dividend**, the price falls by about that amount, and the holder has the cash instead. In both cases the raw price drops, but nobody has lost anything.

**Back-adjusted** prices fix this. The latest prices stay as they are, and the earlier ones are scaled, so that returns make sense across each event.

```python
def adjust(prices: pd.DataFrame, actions: pd.DataFrame) -> pd.DataFrame:
```

| Table | Columns |
|---|---|
| `prices` | `date` (`datetime64[ns]`), `symbol` (`str`), `close` (`float64`), `volume` (`int64`) |
| `actions` | `date` (`datetime64[ns]`), `symbol` (`str`), `kind` (`str`, `"split"` or `"dividend"`), `value` (`float64`) |

An action's `date` is its **ex-date**, the first day when the stock trades without the old shares or the dividend. The `value` of a split is the number of new shares for each old one, so 2.0 for a 2-for-1 and 0.1 for a 1-for-10. The value of a dividend is the cash for each share.

## Requirements

- An action affects the rows of its symbol **before** its ex-date. The ex-date itself and later rows aren't changed by it.
- **Split** with value `v`: multiply those closes by `1 / v`, and those volumes by `v`.
- **Dividends** with a total of `d` on one ex-date: multiply those closes by `1 - d / c`, where `c` is the **raw** close of the symbol's last row before the ex-date. Volumes don't change. If a symbol has several dividends on one date, add them up first.
- If a split and dividends have the same date, apply both factors. The dividend is for each old share, so it needs nothing special. Several splits on one date multiply.
- An ex-date might not be a trading day, or might have no row. The rules above still apply.
- **Ignore** an action if its ex-date is after the symbol's last row, because it hasn't happened yet in this data. One on or before the symbol's first row changes nothing.

Return a new DataFrame with the same rows as `prices`, in the same order and with the same index. It has all the columns of `prices`, then `adj_close` and `adj_volume`, both `float64`. Don't round them.

## Constraints

- Neither table is sorted, and either can be empty or have any index. Don't change them.
- `prices` has at most one row for each date and symbol. Closes are above 0, and there are no missing values.
- `actions` may have symbols that aren't in `prices`. Split values are above 0. The dividends of one date add up to less than the close before it.
- The tests have up to 1,000,000 prices and 20,000 actions.

## Example

ABC pays a dividend of 1.00 on 7 January, and splits 2-for-1 on 8 January:

| date | close | volume | adj_close | adj_volume |
|---|---|---|---|---|
| 5 January | 98.0 | 1000 | 48.51 | 2000 |
| 6 January | 100.0 | 1000 | 49.50 | 2000 |
| 7 January | 99.0 | 1000 | 49.50 | 2000 |
| 8 January | 50.0 | 3000 | 50.00 | 3000 |

The dividend's factor is `1 - 1 / 100 = 0.99`. On 7 January the price fell from 100 to 99, and the holder got 1. So the return was 0, and that's what the adjusted prices show.

## Why this matters

Without adjustment, a 10-for-1 split looks like a loss of 90%, and a momentum strategy will sell because of it. Nearly every study of daily data begins with this step, and mistakes in it are hard to see later.

There's a second lesson. Adjusted prices contain knowledge of the **future**: a price from 2015 depends on dividends paid since. That's fine for returns, and wrong for rules such as "only trade stocks above 5 dollars".
