## Prerequisites

- Working on whole arrays and tables rather than rows: [Python for interviews](/learn/python-for-interviews)
- Positions, returns and costs: [Market making and risk](/learn/market-making-and-risk)

## Task

A colleague has a momentum strategy. It buys stocks that are above their recent average, and sells short those that are below. The backtest shows a Sharpe ratio (the average return divided by its volatility, for a year) of over 30. Real strategies rarely get above 3.

You ran it on `make_sample()`, which makes random prices that nobody can predict:

> ```
> Total return    1256.5%
> Sharpe ratio    33.45
> Drawdown        0.4%
> ```

It's also slow. 200 stocks over 3 years take about 10 seconds, and the full history has a hundred times as much data.

Find every place where the backtest uses something that wasn't known at the time, and fix it. Then make it fast.

## Requirements

`run_backtest(bars, config)` returns a `Result`. For each day `t`:

- `weights.loc[t]` is what's held from the close before `t` until the close of `t`. It's decided with data up to the close before `t`, and no later.
- `returns.loc[t]` is the sum of each weight times its stock's return over that time, less costs. The cost is `cost_bps` of the change in the weights since the day before.

A day's decision is made as follows:

1. **Signal.** The close, divided by the mean of the last `lookback` closes including this one, less 1.
2. **Score.** The signal, less its mean, divided by its sample standard deviation, both over the last `stats_window` signals including this one. It's cut to `max_score` either way.
3. **Universe.** The `universe_size` stocks with the highest average dollar volume in the month before this day's month. A day without a trade counts as zero. The first month has no universe.
4. **Weights.** The scores in the universe, less their average, divided by the sum of their absolute values.

A stock has no score until it has enough prices of its own. During a halt, it keeps its last price.

The Sharpe ratio covers every day of the backtest. The other figures and tools in the file stay as they are, and so do the names and parameters of the public functions.

**Speed:** a backtest of 200 stocks over 3 years must take less than 12 times as long as a similar calculation on whole tables.

## Example

```python
bars = make_sample(stocks=12, days=80, seed=3, halted=0)
a = run_backtest(bars, config).weights

# Raise one stock's close on day 60 by half, and run it again.
b = run_backtest(changed, config).weights
# Day 60's weights are the same in a and b, because they were chosen the day before. Day 61's differ.
```

## Why this matters

Using information from the future is called look-ahead, and it's the most common way for a backtest to be wrong. It never crashes, and it makes the results better, so nobody goes looking for it. Researchers are often given a flawed backtest in interviews and asked what they'd check.
