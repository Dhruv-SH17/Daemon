import numpy as np
import pandas as pd
from harness import best_ms, check, check_frame, metric, perf, sample, test
from solution import backtest

NAN = np.nan


def table(columns, start="2026-01-05"):
    n = len(next(iter(columns.values()))) if columns else 0
    return pd.DataFrame(columns, index=pd.date_range(start, periods=n, freq="B", name="date"), dtype="float64")


def slow(prices, weights, cost_bps):
    """One day and one symbol at a time."""
    held, last, equity, rows = {}, {}, 1.0, []
    for day in prices.index:
        r = {}
        for s in prices.columns:
            p = prices.at[day, s]
            r[s] = p / last[s] - 1 if s in last and not np.isnan(p) else 0.0
            if not np.isnan(p):
                last[s] = p
        gross = sum(w * r[s] for s, w in held.items())
        traded, target = 0.0, {}
        for s in prices.columns:
            w = weights.at[day, s]
            target[s] = 0.0 if np.isnan(w) or s not in last else w
            traded += abs(target[s] - held.get(s, 0.0) * (1 + r[s]) / (1 + gross))
        cost = traded * cost_bps / 10_000
        equity *= 1 + gross - cost
        rows.append((gross, cost, gross - cost, equity))
        held = target
    return pd.DataFrame(rows, index=prices.index, columns=["gross", "cost", "net", "equity"], dtype="float64")


@sample("the example")
def _():
    p, w = table({"A": [100, 110, 99]}), table({"A": [0.5, 0.5, 0]})
    cost = [0.0005, (0.55 / 1.05 - 0.5) / 1000, 0.45 / 0.95 / 1000]
    net = [-cost[0], 0.05 - cost[1], -0.05 - cost[2]]
    check_frame(backtest(p, w, 10.0), pd.DataFrame({"gross": [0, 0.05, -0.05], "cost": cost, "net": net, "equity": np.cumprod(1 + np.array(net))}, index=p.index))


@sample("today's weights don't earn today's return")
def _():
    p, w = table({"A": [100, 200, 200], "B": [50, 50, 100]}), table({"A": [0, 1, 0], "B": [0, 0, 1]})
    got = backtest(p, w, 0.0)
    check_frame(got["gross"], pd.Series([0.0, 0.0, 0.0], index=p.index, name="gross"), what="gross")


@test("rows and columns in another order")
def _():
    p, w = table({"A": [100, 110, 121], "B": [50, 40, 60]}), table({"B": [0.1, 0.2, 0.3], "A": [0.9, -0.5, 0.2]})
    check_frame(backtest(p, w.iloc[[2, 0, 1]], 5.0), slow(p, w, 5.0))


@test("missing prices carry the last one forward")
def _():
    p, w = table({"A": [100, NAN, 120, 120]}), table({"A": [1, 1, 1, 1]})
    check_frame(backtest(p, w, 1.0), slow(p, w, 1.0))


@test("a symbol without a price yet can't be traded")
def _():
    p, w = table({"A": [NAN, NAN, 10, 11]}), table({"A": [0.5, 0.5, 0.5, 0.5]})
    got = backtest(p, w, 100.0)
    check_frame(got, slow(p, w, 100.0))
    check(got["cost"].iloc[:2].eq(0).all(), "there's a cost before the first price")


@test("no days, one day, and no symbols")
def _():
    check_frame(backtest(table({"A": []}), table({"A": []}), 1.0), slow(table({"A": []}), table({"A": []}), 1.0))
    p, w = table({"A": [10]}), table({"A": [0.3]})
    check_frame(backtest(p, w, 1.0), slow(p, w, 1.0))
    none = table({"A": [1, 2]})[[]]
    check_frame(backtest(none, none, 1.0), slow(none, none, 1.0))


@test("random portfolios match one day at a time, and the inputs aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(40):
        n, k = int(rng.integers(1, 30)), int(rng.integers(1, 6))
        names = list("ABCDEF")[:k]
        p = table(dict(zip(names, 100 * np.exp(rng.normal(0, 0.03, (k, n)).cumsum(axis=1)))))
        w = table(dict(zip(names, rng.uniform(-0.5, 0.5, (k, n)))))
        p = p.mask(rng.random(p.shape) < 0.2)
        w = w.mask(rng.random(w.shape) < 0.2)[list(rng.permutation(names))]
        p0, w0 = p.copy(deep=True), w.copy(deep=True)
        bps = float(rng.choice([0, 1, 25]))
        check_frame(backtest(p, w, bps), slow(p, w, bps), what=f"case {i}")
        check_frame(p, p0, what="prices, which you mustn't change,")
        check_frame(w, w0, what="weights, which you mustn't change,")


@perf("2,500 days and 1,000 symbols")
def _():
    rng, shape = np.random.default_rng(2), (2_500, 1_000)
    days = pd.date_range("2016-01-04", periods=shape[0], freq="B")
    p = pd.DataFrame(100 * np.exp(rng.normal(0, 0.02, shape).cumsum(axis=0)), index=days)
    w = pd.DataFrame(rng.normal(0, 0.001, shape), index=days)
    slow_ms = best_ms(lambda: slow(p.iloc[:25], w.iloc[:25], 1.0), 1)
    ms = best_ms(lambda: backtest(p, w, 1.0))
    metric("yours", ms, "ms")
    metric("one symbol at a time, for 1% of the days", slow_ms, "ms")
    check(ms < 25 * slow_ms, "too slow: work on whole tables rather than single cells")
