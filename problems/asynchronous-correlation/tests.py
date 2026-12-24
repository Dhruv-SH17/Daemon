import math

import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import correlations

NAN = np.nan
OPEN = pd.Timestamp("2026-01-05 09:30").as_unit("ns")


def at(seconds): return pd.DatetimeIndex(OPEN.value + (np.asarray(seconds, float) * 1e9).astype("int64")).as_unit("ns")
def s(x): return pd.Timedelta(x, "s")


def ticks(rows):
    """Rows of (seconds after 09:30, symbol, price)."""
    df = pd.DataFrame(rows, columns=["time", "symbol", "price"]).astype({"symbol": "str", "price": "float64"})
    df["time"] = at(df["time"])
    return df


def from_table(table, step=60):
    return ticks([(i * step, name, p) for name, prices in table.items() for i, p in enumerate(prices) if p is not None])


def slow(t, grid, max_age, min_overlap):
    names = sorted(set(t["symbol"]))
    returns = {}
    for name in names:
        mine = [(x.value, i, p) for i, (x, q, p) in enumerate(zip(t["time"], t["symbol"], t["price"])) if q == name]
        sampled = []
        for g in grid:
            time, _, p = max((m for m in mine if m[0] <= g.value), default=(None, 0, NAN))
            sampled.append(p if time is not None and g.value - time <= max_age.as_unit("ns").value else NAN)
        returns[name] = [math.log(b / a) for a, b in zip(sampled, sampled[1:])]
    out = pd.DataFrame(NAN, index=names, columns=names, dtype="float64")
    for a in names:
        for b in names:
            both = [(x, y) for x, y in zip(returns[a], returns[b]) if not math.isnan(x + y)]
            if len(both) >= min_overlap:
                x, y = np.array(both).T
                if x.any() and y.any():
                    x, y = x - x.mean(), y - y.mean()
                    out.loc[a, b] = (x @ y) / math.sqrt((x @ x) * (y @ y))
    return out


@sample("the example")
def _():
    t = from_table({"A": [100, 101, 100, 102, 101], "B": [50, 51, 50, 52, 51], "C": [10, None, None, 11, 12]})
    # C's first price is 60 seconds old at 09:31, so with a max_age of 90 it's still used there.
    t = t[~((t["symbol"] == "C") & (t["time"] == OPEN))]
    t = pd.concat([t, ticks([(-40, "C", 10)])])
    x, y = np.diff(np.log([100, 101, 100, 102, 101])), np.diff(np.log([50, 51, 50, 52, 51]))
    r = np.corrcoef(x, y)[0, 1]
    names = ["A", "B", "C"]
    check_frame(correlations(t, at(np.arange(5) * 60), s(90), 3), pd.DataFrame([[1, r, NAN], [r, 1, NAN], [NAN] * 3], names, names))


@sample("each pair uses its own times")
def _():
    t = from_table({"A": [10, 11, 10, 12, 13, 12], "B": [None, None, 5, 6, 5, 7], "C": [3, 4, 3, 4, 5, None]})
    check_frame(correlations(t, at(np.arange(6) * 60), s(30), 3), slow(t, at(np.arange(6) * 60), s(30), 3))


@test("a price exactly max_age old counts, and an older one doesn't")
def _():
    t = ticks([(0, "A", 10), (60, "A", 11), (120, "A", 10), (180, "A", 12)])
    grid = at([30, 90, 150, 210])
    check_eq(float(correlations(t, grid, s(30), 3).iloc[0, 0]), 1.0, "with max_age = 30 s, A with itself")
    check(np.isnan(correlations(t, grid, s(30) - pd.Timedelta(1, "ns"), 3).iloc[0, 0]), "1 ns too old should be missing")


@test("the last of several ticks at one time counts")
def _():
    t = ticks([(60, "A", 99), (60, "A", 11), (0, "A", 10), (120, "A", 10), (180, "A", 12), (0, "B", 5), (60, "B", 6), (120, "B", 5), (180, "B", 9)])
    grid = at([0, 60, 120, 180])
    check_frame(correlations(t, grid, s(30), 3), slow(t, grid, s(30), 3))


@test("prices that never move have no correlation")
def _():
    t = from_table({"A": [10, 11, 10, 12, 13], "B": [5, 5, 5, 5, 5], "C": [5, 5, 5, 5, 6]})
    got = correlations(t, at(np.arange(5) * 60), s(30), 3)
    check(got["B"].isna().all() and got.loc["B"].isna().all(), "B never moves, so its row and column should be NaN")
    check_frame(got, slow(t, at(np.arange(5) * 60), s(30), 3))


@test("no ticks, and grids that are empty or too short")
def _():
    check_eq(correlations(ticks([]), at([0, 60]), s(60), 3).shape, (0, 0), "the shape")
    t = from_table({"B": [1, 2, 3], "A": [1, 2, 3]})
    for grid in (at([]), at([60]), at([0, 60])):
        check_frame(correlations(t, grid, s(60), 3), pd.DataFrame(NAN, index=["A", "B"], columns=["A", "B"], dtype="float64"))


@test("random ticks match one pair at a time, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(40):
        n = int(rng.integers(5, 250))
        t = ticks({"time": rng.integers(0, 600, n), "symbol": rng.choice(["ab", "B", "C", "D"], n, p=[0.5, 0.3, 0.15, 0.05]), "price": 100 + rng.integers(-20, 21, n) / 10})
        t.index = rng.integers(0, 9, n)
        before = t.copy(deep=True)
        grid = at(np.sort(rng.choice(660, 25, replace=False)))
        args = s(int(rng.choice([5, 30, 1000]))), int(rng.integers(3, 12))
        got = correlations(t, grid, *args)
        check_frame(got, slow(t, grid, *args), what=f"case {i}")
        check(not (got.abs() > 1).any(axis=None), "a correlation is outside -1 to 1")
        check_frame(t, before, what="ticks, which you mustn't change,")


@perf("300 symbols, 2,000 grid times and 600,000 ticks")
def _():
    rng, n = np.random.default_rng(2), 600_000
    names = np.array([f"S{i:03}" for i in range(300)])
    t = ticks({"time": rng.uniform(0, 20_000, n), "symbol": rng.choice(names, n), "price": 100 + rng.normal(0, 1, n)})
    ms = best_ms(lambda: correlations(t, at(np.arange(2_000) * 10), s(20), 100), 1)
    metric("time", ms, "ms")
    check(ms < 15_000, "too slow: this should take a second or two")
