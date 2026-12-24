import io
import math

import numpy as np
import pandas as pd

from harness import best_ms, check, check_array, check_close, check_eq, check_raises, metric, perf, sample, test
from solution import (Config, Result, by_stock, clean, compare, drawdown, format_report, information_coefficient, load_bars, make_sample,
                      market_beta, monthly_returns, run_backtest, sharpe, summarise, worst_days, yearly_table)

SMALL = Config(lookback=5, stats_window=10, universe_size=8)


def by_hand(bars, config):
    """The weights and returns, worked out slowly, with each day using only what was known before it."""
    prices, dollars = {}, {}
    for row in bars.sort_values("date", kind="stable").itertuples():
        if row.close > 0 and row.volume >= 0:
            prices.setdefault(row.date, {})[row.symbol] = row.close
            dollars.setdefault(row.date, {})[row.symbol] = row.close * row.volume
    dates = sorted(prices)
    symbols = sorted({s for day in prices.values() for s in day})
    history = {s: [] for s in symbols}
    signals = {s: [] for s in symbols}
    held = {s: 0.0 for s in symbols}
    target = dict(held)
    weights, returns = [], []
    for date in dates:
        cost = sum(abs(target[s] - held[s]) for s in symbols) * config.cost_bps / 10_000
        held = target
        gain = 0.0
        for s in symbols:
            known = history[s]
            price = prices[date].get(s, known[-1] if known else math.nan)
            if held[s]:
                gain += held[s] * (price / known[-1] - 1)
            if not math.isnan(price):
                known.append(price)
            recent = known[-config.lookback:]
            signals[s].append(price / (sum(recent) / config.lookback) - 1 if len(recent) == config.lookback else math.nan)
        weights.append([held[s] for s in symbols])
        returns.append(gain - cost)

        month = (date.year, date.month)
        earlier = [d for d in dates if (d.year, d.month) < month]
        members = []
        if earlier:
            last = (earlier[-1].year, earlier[-1].month)
            days = [d for d in earlier if (d.year, d.month) == last]
            volume = {s: sum(dollars[d].get(s, 0.0) for d in days) for s in symbols}
            members = sorted((s for s in symbols if volume[s] > 0), key=lambda s: (-volume[s], s))[:config.universe_size]
        scores = {}
        for s in members:
            recent = signals[s][-config.stats_window:]
            if len(recent) == config.stats_window and not any(map(math.isnan, recent)):
                deviation = float(np.std(recent, ddof=1))
                if deviation > 0:
                    score = (recent[-1] - sum(recent) / len(recent)) / deviation
                    scores[s] = max(-config.max_score, min(config.max_score, score))
        target = {s: 0.0 for s in symbols}
        if scores:
            mean = sum(scores.values()) / len(scores)
            total = sum(abs(v - mean) for v in scores.values())
            if total > 1e-12:
                target.update({s: (v - mean) / total for s, v in scores.items()})
    return dates, symbols, np.array(weights), np.array(returns)


def same_until(full, part, what):
    """Everything in `part` must also be in `full`: later data can't change earlier days."""
    n = len(part.returns)
    columns = list(part.weights.columns)
    check_array(full.weights[columns].to_numpy()[:n], part.weights.to_numpy(), 1e-7, f"weights, {what}")
    check_array(full.returns.to_numpy()[:n], part.returns.to_numpy(), 1e-7, f"returns, {what}")


@sample("nothing to find in random prices")
def _():
    # With no costs, the average of many random backtests must be about zero.
    ratios = [sharpe(run_backtest(make_sample(stocks=20, days=150, seed=seed), Config(10, 20, 15, 3.0, 0.0)).returns) for seed in range(6)]
    average = sum(ratios) / len(ratios)
    metric("average Sharpe ratio", average, "")
    check(abs(average) < 2, f"the prices are random, but the average Sharpe ratio of 6 backtests is {average:.1f}")


@sample("a day's own close can't change what's held that day")
def _():
    bars = make_sample(stocks=12, days=80, seed=3, halted=0)
    day = sorted(bars["date"].unique())[60]
    changed = bars.copy()
    jump = (changed["date"] == day) & (changed["symbol"] == "S004")
    changed.loc[jump, "close"] *= 1.5
    a, b = run_backtest(bars, SMALL).weights, run_backtest(changed, SMALL).weights
    check(a.loc[day].abs().sum() > 0.99, "there should be positions on day 60")
    check_array(b.loc[day].to_numpy(), a.loc[day].to_numpy(), 1e-9, "weights on the day of the jump")
    check(not np.allclose(a.iloc[61], b.iloc[61]), "the jump should change the weights on the day after it")


@test("later data can't change earlier days")
def _():
    bars = make_sample(stocks=15, days=130, seed=5, halted=0.03)
    full = run_backtest(bars, SMALL)
    dates = sorted(bars["date"].unique())
    for n in (30, 47, 66, 70, 101, 129):
        same_until(full, run_backtest(bars[bars["date"] <= dates[n - 1]], SMALL), f"with only the first {n} days")


@test("the same as working it out by hand")
def _():
    for seed, config in [(1, SMALL), (2, Config(3, 7, 4, 1.0, 20.0)), (6, Config(8, 5, 100, 2.0, 0.0))]:
        bars = make_sample(stocks=14, days=120, seed=seed, halted=0.04)
        dates, symbols, weights, returns = by_hand(bars, config)
        got = run_backtest(bars.sample(frac=1, random_state=seed), config)
        check_eq(list(got.weights.index), dates, "dates")
        check_eq(list(got.weights.columns), symbols, "symbols")
        check_array(got.weights.to_numpy(), weights, 1e-7, "weights")
        check_array(got.returns.to_numpy(), returns, 1e-7, "returns")


@test("bad and repeated rows")
def _():
    bars = make_sample(stocks=10, days=70, seed=4)
    wrong = bars.iloc[[100, 300]].assign(close=1.0)
    zero = bars.iloc[[5]].assign(symbol="ZERO", close=0.0)
    before = bars.copy()
    mixed = pd.concat([wrong, bars, zero], ignore_index=True)
    want, got = run_backtest(bars, SMALL), run_backtest(mixed, SMALL)
    check_array(got.weights.to_numpy(), want.weights.to_numpy(), 1e-9, "weights")
    check(bars.equals(before), "the bars mustn't be changed")
    check_eq(len(clean(mixed)), len(bars), "rows after cleaning")
    check_raises(ValueError, run_backtest, bars.drop(columns="volume"), SMALL)
    check_raises(ValueError, Config, lookback=1)


@test("weights and costs")
def _():
    result = run_backtest(make_sample(stocks=20, days=120, seed=9), SMALL)
    weights = result.weights.to_numpy()
    gross = np.abs(weights).sum(axis=1)
    check(np.all(np.isclose(gross, 1) | np.isclose(gross, 0)), "absolute weights must sum to 1 or 0")
    check(np.allclose(weights.sum(axis=1), 0), "weights must sum to 0")
    check(gross[-1] > 0.5, "there should be positions at the end")
    traded = np.abs(np.diff(weights, axis=0, prepend=0)).sum(axis=1)
    check_array(result.costs.to_numpy(), traded * 5 / 10_000, 1e-9, "costs")


@test("the report's figures")
def _():
    dates = pd.bdate_range("2024-01-30", periods=5)
    returns = pd.Series([0.0, 0.10, -0.20, 0.0, 0.05], index=dates)
    values = [0.0, 0.10, -0.20, 0.0, 0.05]
    check_close(sharpe(returns), np.mean(values) / np.std(values, ddof=1) * math.sqrt(252), what="sharpe")
    check_close(drawdown(returns), 0.2, what="drawdown")
    check_close(drawdown(pd.Series([-0.1, 0.05], index=dates[:2])), 0.1, what="drawdown from the start")
    check(math.isnan(sharpe(returns[:1])), "one day has no Sharpe ratio")
    monthly = monthly_returns(returns)
    check_eq([str(m) for m in monthly.index], ["2024-01", "2024-02"], "months")
    check_array(monthly.to_numpy(), [0.10, 0.8 * 1.05 - 1], what="monthly returns")
    check_eq(yearly_table(returns).shape, (1, 2), "shape of the yearly table")
    weights = pd.DataFrame({"A": [0.0, 0.5, 0.5, 0.5, -0.5], "B": [0.0, -0.5, -0.5, -0.5, 0.5]}, index=dates)
    result = Result(weights, returns, pd.Series(0.001, index=dates))
    figures = summarise(result)
    check_eq(figures["days"], 5, "days")
    check_close(figures["daily_turnover"], 3 / 5, what="daily_turnover")
    check_close(figures["total_cost"], 0.005, what="total_cost")
    check_close(figures["total_return"], 1.1 * 0.8 * 1.05 - 1, what="total_return")
    check("2024-02" in format_report(result), "the report should list the months")


@test("a stock that's listed at the end of a month")
def _():
    bars = make_sample(stocks=6, days=90, seed=12, halted=0)
    dates = sorted(bars["date"].unique())
    first = max(d for d in dates if (d.year, d.month) == (2024, 2)) - pd.Timedelta(days=4)
    bars = bars[(bars["symbol"] != "S002") | (bars["date"] >= first)]
    config = Config(5, 10, 6)
    _, _, weights, returns = by_hand(bars, config)
    got = run_backtest(bars, config)
    check_array(got.weights.to_numpy(), weights, 1e-7, "weights")
    check_array(got.returns.to_numpy(), returns, 1e-7, "returns")
    held = got.weights["S002"]
    check(not held[held.index < first + pd.Timedelta(days=15)].any(), "a new stock needs enough prices of its own before it's held")
    check(held.any(), "it should be held later")


@test("the research tools")
def _():
    bars = load_bars(io.StringIO("symbol,date,close,volume,note\nA,2024-01-31,10,5,x\nNA,2024-02-01,11,6,y\n"))
    check_eq([d.isoformat()[:10] for d in bars["date"]], ["2024-01-31", "2024-02-01"], "dates")
    check_eq(bars["close"].tolist(), [10.0, 11.0], "closes")
    dates = pd.bdate_range("2024-01-01", periods=3)
    closes = pd.DataFrame({"A": [10.0, 11.0, 11.0], "B": [10.0, 10.0, 12.0], "C": [10.0, 9.0, 9.9]}, index=dates)
    scores = pd.DataFrame({"A": [3.0, 1.0, 1.0], "B": [2.0, 2.0, 2.0], "C": [1.0, 3.0, np.nan]}, index=dates)
    check_array(information_coefficient(scores, closes).to_numpy(), [1.0, 0.5, np.nan], what="information coefficient")
    weights = pd.DataFrame({"A": [0.0, 0.5, 0.5], "B": [0.0, -0.5, 0.0], "C": [0.0, 0.0, -0.5]}, index=dates)
    result = Result(weights, pd.Series(0.0, index=dates), pd.Series(0.0, index=dates))
    parts = by_stock(result, closes)
    check_eq(list(parts.index), ["A", "B", "C"], "order of the stocks")
    check_array(parts.to_numpy(), [0.05, 0.0, -0.05], what="contributions")
    market = closes.pct_change(fill_method=None).mean(axis=1)
    check_close(market_beta(market * 2 + 0.01, closes), 2, what="beta")
    check_eq(worst_days(pd.Series([0.1, -0.2, -0.1], index=dates), 2).tolist(), [-0.2, -0.1], "worst days")
    sample_bars = make_sample(stocks=10, days=60, seed=1)
    table = compare(sample_bars, {"small": SMALL, "free": Config(5, 10, 8, 3.0, 0.0)})
    check_eq(list(table.index), ["small", "free"], "names")
    check_close(table.loc["free", "total_cost"], 0, what="total_cost")


def vectorised(bars):
    """About the least work that the strategy needs, as something to compare the time with."""
    table = bars.pivot(index="date", columns="symbol", values="close").ffill()
    signal = table / table.rolling(20).mean() - 1
    scores = (signal - signal.rolling(60).mean()) / signal.rolling(60).std()
    return (scores.div(scores.abs().sum(axis=1), axis=0).shift(1) * table.pct_change(fill_method=None)).sum(axis=1)


@perf("200 stocks over 3 years")
def _():
    bars = make_sample(stocks=200, days=750, seed=1)
    baseline = best_ms(lambda: vectorised(bars))
    ours = best_ms(lambda: run_backtest(bars), repeats=1)
    if ours < 20 * baseline:
        ours = min(ours, best_ms(lambda: run_backtest(bars)))
    metric("run_backtest", ours, "ms")
    metric("a similar calculation on whole tables", baseline, "ms")
    check(ours < 12 * baseline, f"it took {ours / baseline:.0f} times as long as a similar calculation on whole tables")
