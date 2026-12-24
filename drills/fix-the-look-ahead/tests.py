import math
import statistics

import numpy as np
import pandas as pd
from harness import check, check_frame, sample, test
from solution import backtest

COLUMNS = ["signal", "position", "gross", "cost", "net"]


def table(opens, closes):
    index = pd.date_range("2026-01-05", periods=len(opens), freq="B", unit="ns", name="day")
    index.freq = None
    return pd.DataFrame({"open": opens, "close": closes}, index=index, dtype="float64")


def random_bars(rng, n, missing=0.08):
    close = 100 * np.exp(np.cumsum(rng.normal(0, 0.02, n)))
    opens = close * np.exp(rng.normal(0, 0.005, n))
    close[rng.random(n) < missing] = np.nan
    return table(opens, close)


def slow(bars, lookback, cost_bps):
    opens, closes, seen, signals, rows = bars["open"].tolist(), bars["close"].tolist(), [], [], []
    for t in range(len(opens)):
        seen.append(closes[t] if not math.isnan(closes[t]) else seen[-1] if seen else math.nan)
        last, signal = seen[-lookback:], 0.0
        if len(last) == lookback and not any(math.isnan(c) for c in last):
            z = (last[-1] - statistics.fmean(last)) / statistics.stdev(last)
            signal = -1.0 if z > 1 else 1.0 if z < -1 else 0.0
        signals.append(signal)
        position = signals[t - 1] if t else 0.0
        gross = position * (opens[t + 1] / opens[t] - 1) if t + 1 < len(opens) else 0.0
        cost = abs(position - (rows[-1][1] if rows else 0.0)) * cost_bps / 10_000
        rows.append((signal, position, gross, cost, gross - cost))
    return pd.DataFrame(rows, columns=COLUMNS, index=bars.index, dtype="float64")


@sample("the example")
def _():
    bars = table([100, 100, 102, 104, 103, 99], [100, 101, 104, 103, 98, 99])
    check_frame(backtest(bars, 3, 10), pd.DataFrame({
        "signal": [0.0, 0, -1, 0, 1, 0], "position": [0.0, 0, 0, -1, 0, 1],
        "gross": [0, 0, 0, 1 / 104, 0, 0], "cost": [0, 0, 0, 0.001, 0.001, 0.001],
        "net": [0, 0, 0, 1 / 104 - 0.001, -0.001, -0.001]}, index=bars.index))


@sample("later bars can't change earlier decisions")
def _():
    rng = np.random.default_rng(5)
    for _ in range(30):
        bars = random_bars(rng, 60)
        k = int(rng.integers(5, 55))
        changed = bars.copy()
        changed.iloc[k + 1:] *= rng.uniform(0.5, 2, (59 - k, 2))
        a, b = backtest(bars, 5, 10), backtest(changed, 5, 10)
        for column, rows in (("signal", k + 1), ("position", k + 2)):
            differ = np.flatnonzero(a[column].to_numpy()[:rows] != b[column].to_numpy()[:rows])
            check(len(differ) == 0, f"changing the bars after row {k} changed `{column}` in row {differ[0] if len(differ) else 0}")


@test("a missing close uses the one before it")
def _():
    nan = math.nan
    bars = table([10, 10, 10, 11, 12, 13, 14, 15], [nan, 10, 11, nan, 14, 9, nan, 20])
    check_frame(backtest(bars, 3, 0), slow(bars, 3, 0))


@test("fewer days than the lookback, and no days")
def _():
    for n in (0, 1, 4):
        bars = table(np.arange(10.0, 10 + n), np.arange(10.0, 10 + n))
        check_frame(backtest(bars, 5, 10), slow(bars, 5, 10), what=f"{n} days")


@test("random bars match one day at a time, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(40):
        lookback = int(rng.integers(4, 15))
        bars = random_bars(rng, int(rng.integers(1, 150)), 0.05)
        # A window of equal closes has no spread, so its z-score isn't defined.
        if (bars["close"].ffill().rolling(lookback).std() == 0).any():
            continue
        before = bars.copy(deep=True)
        check_frame(backtest(bars, lookback, 5), slow(bars, lookback, 5), what=f"case {i}, lookback = {lookback}")
        check_frame(bars, before, what="bars, which you mustn't change,")
