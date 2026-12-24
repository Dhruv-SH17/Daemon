## Prerequisites

- Alignment, `shift` and missing data: [pandas for market data](/learn/pandas-for-market-data)

## Task

A strategy decides on a set of weights at each day's close. Work out what it would have earned, after paying to trade.

```python
def backtest(prices: pd.DataFrame, weights: pd.DataFrame, cost_bps: float) -> pd.DataFrame:
```

- `prices` holds closing prices, with one row for each day and one column for each symbol. NaN means there was no price that day.
- `weights` holds the target weights. A weight of 0.5 means half of the portfolio's value, and -0.2 is a short position of a fifth. Row `t` was decided using the closing prices of day `t`, and is traded at that same close. NaN means 0.
- `cost_bps` is the cost of trading, in basis points of the amount traded. One basis point is 0.01%.

## Requirements

For each day `t`, in this order:

1. **Returns.** Symbol `s` returns `r = price[t] / price[t-1] - 1`. Where a price is missing, use the latest one before it. If there isn't one, the return is 0.
2. **Gross return.** The sum over all symbols of yesterday's target weight times today's return. The first day's is 0.
3. **Drift.** The returns have moved yesterday's weights. Each is now `weight * (1 + r) / (1 + gross)`. Before the first day, all are 0.
4. **Cost.** You trade from the drifted weights to today's targets. The cost is the sum of the absolute changes, times `cost_bps / 10,000`.
5. **Net return.** The gross return minus the cost.

If a symbol has had no price up to and including day `t`, treat its target for day `t` as 0, because nobody could have traded it.

Return a new DataFrame with the same index as `prices`, and these `float64` columns in this order: `gross`, `cost`, `net` and `equity`. `equity` is the value of 1 invested before the first day: the product of `1 + net` up to and including that day.

## Constraints

- `weights` has the same days and symbols as `prices`, but its rows and columns may be in another order. The days in `prices` are sorted and unique, and so are the symbols in each table, though not sorted.
- There can be no days or no symbols. With no symbols, every return is 0.
- Prices are above 0, and the gross return is always above -1.
- Don't change the inputs.
- The tests use 2,500 days and 1,000 symbols.

## Example

One symbol, with `cost_bps=10`:

| Day | Price | Weight | gross | cost | net |
|---|---|---|---|---|---|
| 1 | 100 | 0.5 | 0 | 0.0005 | -0.0005 |
| 2 | 110 | 0.5 | 0.05 | 0.0000238 | 0.0499762 |
| 3 | 99 | 0.0 | -0.05 | 0.000473684 | -0.050473684 |

On day 2, the weight has drifted to 0.5 * 1.1 / 1.05, about 0.5238. Going back to 0.5 trades 0.0238 of the portfolio.

## Why this matters

**Look-ahead** is the most common mistake in backtests, and the most expensive. If today's weights earn today's return, the strategy is trading on a price it hasn't seen yet, and almost any signal looks brilliant.

Interviewers often hand over a short backtest and ask what's wrong with it. Look at the shift first, then at the costs.
