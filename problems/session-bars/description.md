## Prerequisites

- Time zones, `groupby` and `reindex`: [pandas for market data](/learn/pandas-for-market-data)

## Task

Turn the trades of one US stock into bars. Each bar covers a fixed number of minutes, and has the first, highest, lowest and last price, and the volume.

```python
def session_bars(trades: pd.DataFrame, minutes: int) -> pd.DataFrame:
```

`trades` has the columns `time` (`datetime64[ns, UTC]`), `price` (`float64`) and `size` (`int64`). Its rows are sorted by time. Trades with the same time happened in the order of their rows.

## Requirements

- A **session** is from 09:30 to 16:00 in New York, `America/New_York`. Ignore trades outside it.
- The bar labelled `s` has the trades from `s` up to, but not including, `s` plus `minutes`. The first bar of a session starts at 09:30.
- Trades at exactly 16:00:00 are the closing auction. They belong to the session's last bar.
- Return bars for every date with at least one trade in its session. Each of those sessions has **all** of its bars, `390 / minutes` of them. Other dates have none.
- A bar without trades has a volume of 0, and its four prices are all the `close` of the bar before. Don't carry prices over from an earlier session: before the first trade of a session, the prices are NaN.

The result is sorted by time, and has:

| | Name | Type |
|---|---|---|
| Index | `time`, the start of the bar | `datetime64[ns, America/New_York]` |
| Columns, in order | `open`, `high`, `low`, `close` | `float64` |
| | `volume`, the total size | `int64` |
| | `trades`, the number of trades | `int64` |

The index has no `freq`. Don't change the input.

## Constraints

- `minutes` divides 390 exactly.
- `trades` may be empty, or have no trades in any session. Return an empty DataFrame with the same types.
- Prices are never missing. Ignore holidays and early closes.
- The tests include the days when the clocks change.

## Example

With `minutes=195`, and trades on Monday 2026-01-05 (New York is 5 hours behind UTC):

| UTC | Price | Size |
|---|---|---|
| 14:00:00 | 9.0 | 10 |
| 15:00:00 | 10.0 | 100 |
| 16:00:00 | 12.0 | 50 |
| 17:00:00 | 11.0 | 25 |

The first is at 09:00 in New York, so it's ignored. The second bar is empty:

| time | open | high | low | close | volume | trades |
|---|---|---|---|---|---|---|
| 09:30 | 10.0 | 12.0 | 10.0 | 11.0 | 175 | 3 |
| 12:45 | 11.0 | 11.0 | 11.0 | 11.0 | 0 | 0 |

## Why this matters

Bars are what most research starts from. Every choice here changes the results of a backtest: whether the label is the start or the end, what an empty bar holds, and which bar gets the closing auction, which can be a tenth of the day's volume.

If you label a bar with its start and then trade on it at that time, you've used up to a whole bar of the future. Interviewers like to ask about that.
