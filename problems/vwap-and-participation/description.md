## Prerequisites

- `groupby`, joins and time zones: [pandas for market data](/learn/pandas-for-market-data)

## Task

The **VWAP**, or volume-weighted average price, is the total money traded divided by the total volume. Traders compare their own VWAP with the market's to see how well an order was filled. **Participation** is your share of the volume.

```python
def summary(market: pd.DataFrame, fills: pd.DataFrame) -> pd.DataFrame:
```

`market` has every trade in the market, including yours. `fills` has only yours. Both have the columns `time` (`datetime64[ns, UTC]`), `symbol` (`str`), `price` (`float64`) and `size` (`int64`, above 0).

## Requirements

Return one row for each symbol and day that appears in either table, sorted by `date`, then `symbol`, with the index 0, 1, 2 and so on:

| Column | Type | Contents |
|---|---|---|
| `date` | `datetime64[ns]`, no time zone | Midnight of the date **in New York** (`America/New_York`) |
| `symbol` | `str` | |
| `market_volume` | `int64` | Total size in `market`, or 0 if there are no trades |
| `market_vwap` | `float64` | NaN if there are no market trades |
| `our_volume` | `int64` | Total size in `fills`, or 0 |
| `our_vwap` | `float64` | NaN if there are no fills |
| `participation` | `float64` | `our_volume / market_volume`, or NaN if the market volume is 0 |

Market data can have gaps, so there can be fills on a day with no market trades.

## Constraints

- The tables aren't sorted, can have any index, and can be empty. There are no missing values. Don't change them.
- There can be 1,000,000 rows and thousands of symbols, so don't call a Python function for each group.

## Example

| market | symbol | price | size |
|---|---|---|---|
| 2026-01-05 15:00 | ABC | 10.0 | 100 |
| 2026-01-05 16:00 | ABC | 11.0 | 300 |
| 2026-01-06 02:00 | ABC | 12.0 | 100 |

With one fill of 50 at 10.0, at 2026-01-05 15:00:

| date | symbol | market_volume | market_vwap | our_volume | our_vwap | participation |
|---|---|---|---|---|---|---|
| 2026-01-05 | ABC | 500 | 11.0 | 50 | 10.0 | 0.1 |

At 02:00 UTC on the 6th, it's still 21:00 on the 5th in New York.

## Why this matters

This is a typical first question in a practical round, and close to a report that every trading desk runs each night. It's easy to get nearly right. The marks go to the details: the trading day in the exchange's own time zone, days that only one side has, and integers that quietly become floats.
