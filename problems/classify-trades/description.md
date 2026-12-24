## Prerequisites

- `merge_asof` and `groupby`: [pandas for market data](/learn/pandas-for-market-data)
- The drill [As-Of Join](/drills/asof-join) builds the same join by hand, in C++
- What the bid, ask and midpoint are: [Markets and orders](/learn/markets-and-orders)

## Task

A public record of trades doesn't say who started each one. If a buyer crossed the spread, the trade was at or near the ask, and if a seller did, it was near the bid. Work it out with the **Lee-Ready** method: compare with the quote first, and with earlier trades if that doesn't settle it.

```python
def classify(trades: pd.DataFrame, quotes: pd.DataFrame) -> pd.DataFrame:
```

| Table | Columns |
|---|---|
| `trades` | `time` (`datetime64[ns]`), `symbol` (`str`), `price` (`int64`, in ticks), `size` (`int64`) |
| `quotes` | `time` (`datetime64[ns]`), `symbol` (`str`), `bid` and `ask` (`int64`, in ticks) |

## Requirements

**The quote in force** for a trade is the latest quote for its symbol with a time **strictly before** the trade's. A quote with the same time may be the result of the trade, so it doesn't count. If several quotes for the symbol have that latest time, use the one that comes last in `quotes`.

**The side** is 1 for a buy, -1 for a sell and 0 for unknown:

1. If there's a quote in force, compare the price with its midpoint. Above it is a buy, and below it is a sell.
2. If the price is exactly at the midpoint, or there's no quote, use the **tick test**. Take the trades of the same symbol before this one, and find the latest whose price is different from this one's. If this price is higher, it's a buy, and if it's lower, it's a sell.
3. If there's no such trade, the side is 0.

"Before this one" means in order of time. Trades with the same time are in the order of their rows in `trades`.

**The result** is a new DataFrame with the same rows as `trades`, in the same order and with the same index. It has all the columns of `trades`, then `bid` and `ask` (`float64`, NaN where there's no quote), and `side` (`int8`).

## Constraints

- Neither table is sorted, and either can be empty. The index of each can be anything, including repeated values. Don't change them.
- Prices are below 2^40. There are no missing values.
- There can be 1,000,000 rows in each table, so don't loop over them.

## Example

Quotes for ABC: 100 / 104 at 09:30:00, and 101 / 105 at 09:30:02.

| Trade time | Price | Quote in force | Side | Why |
|---|---|---|---|---|
| 09:30:01 | 104 | 100 / 104 | 1 | Above 102 |
| 09:30:02 | 102 | 100 / 104 | -1 | At the midpoint, and lower than 104. The quote at 09:30:02 doesn't count |
| 09:30:03 | 102 | 101 / 105 | -1 | Below 103 |

## Why this matters

The balance of buying and selling is one of the most useful short-term signals, and almost all of the work in using it is this join. It's also a favourite interview exercise, because there are several ways to go quietly wrong: using a quote from the same instant or later, mixing up symbols, or returning rows in another order.
