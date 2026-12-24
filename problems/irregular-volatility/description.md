## Prerequisites

- Times, units and missing data: [pandas for market data](/learn/pandas-for-market-data)
- Averages that forget old data. [Running Statistics](/problems/running-stats) builds one in C++

## Task

Prices arrive at irregular times: ten in one second, and then none for a minute. Estimate the current volatility after each one, giving recent moves more weight.

```python
def ewm_volatility(prices: pd.Series, halflife: pd.Timedelta,
                   max_gap: pd.Timedelta, horizon: pd.Timedelta) -> pd.Series:
```

`prices` has a `DatetimeIndex` that's sorted, and may have repeated times. NaN means the price is missing.

## Requirements

1. **Leave out missing prices.** A **move** goes from one price to the next one that isn't missing. It has a log return `r`, a length `d` in seconds, and an end time.
2. **Leave out moves longer than `max_gap`**, such as those over a night or a halt. Neither their return nor their length counts. A move of exactly `max_gap` stays.
3. The **variance per second** at time `t` uses all the moves that have ended so far:

   `variance = sum(w * r²) / sum(w * d)`, where `w = 0.5 ** ((t - end) / halflife)`

   So a move that ended one half-life ago counts half as much as one ending now.
4. The result is `sqrt(variance * horizon)`, with `horizon` in seconds. That's the volatility over a time of that length.

Return a new `float64` Series with the same index and name as `prices`:

- A row with a missing price, or with a move that's left out, still gets an estimate, from the moves up to there.
- It's NaN while there have been no moves, or if their lengths add up to 0.
- With repeated times, each row uses the moves up to its own row.

## Constraints

- Prices are above 0. The Series may be empty, and the index can have any unit and a time zone.
- All three `Timedelta` values are above 0.
- The time from first to last can be **millions of half-lives**. Where times repeat, it's at most 500.
- There can be 1,000,000 prices. Don't change the input.
- Results must be within a relative error of 1e-6.

## Example

With a half-life of 10 seconds, a maximum gap of 60 seconds and a horizon of 1 second:

| Time | Price | Move | Result |
|---|---|---|---|
| 0 s | 100 | | NaN |
| 10 s | 101 | r = 0.00995, d = 10 | 0.003147 |
| 20 s | 101 | r = 0, d = 10 | 0.001817 |
| 1000 s | 150 | Left out, as d = 980 | 0.001817 |

At 20 s, the variance is `(0.5 * 0.00995²) / (0.5 * 10 + 10)`.

## Why this matters

Quoting, position limits and trade sizes all need a current volatility. The usual formula assumes evenly spaced data. On ticks, it forgets quickly when the market is busy and slowly when it's quiet, so its half-life is never the one you asked for.

The obvious way to vectorise the sum multiplies everything by an exponential of the time. It works in a short test, and overflows in production.
