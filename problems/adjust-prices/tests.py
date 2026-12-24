import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import adjust

DAY = pd.Timestamp("2026-01-05").as_unit("ns").value  # a Monday


def dated(rows, types):
    """The first column is in days after 5 January 2026."""
    df = pd.DataFrame(rows, columns=["date", *types]).astype({"date": "int64", **types})
    df["date"] = pd.to_datetime(DAY + df["date"] * 86_400 * 10**9, unit="ns")
    return df


def prices(rows): return dated(rows, {"symbol": "str", "close": "float64", "volume": "int64"})
def actions(rows): return dated(rows, {"symbol": "str", "kind": "str", "value": "float64"})


def slow(p, a):
    close, volume = p["close"].tolist(), [float(v) for v in p["volume"]]
    rows = list(p.itertuples(index=False))
    for date, symbol in sorted({(x.date, x.symbol) for x in a.itertuples(index=False)}):
        mine = [(r.date, i) for i, r in enumerate(rows) if r.symbol == symbol]
        before = [m for m in mine if m[0] < date]
        if not before or max(mine)[0] < date:
            continue
        today = [x for x in a.itertuples(index=False) if x.date == date and x.symbol == symbol]
        split = float(np.prod([x.value for x in today if x.kind == "split"]))
        factor = 1 - sum(x.value for x in today if x.kind == "dividend") / rows[max(before)[1]].close
        for _, i in before:
            close[i] *= factor / split
            volume[i] *= split
    return p.assign(adj_close=np.array(close, float), adj_volume=np.array(volume, float))


@sample("the example")
def _():
    p = prices([(0, "ABC", 98, 1000), (1, "ABC", 100, 1000), (2, "ABC", 99, 1000), (3, "ABC", 50, 3000)])
    a = actions([(2, "ABC", "dividend", 1.0), (3, "ABC", "split", 2.0)])
    check_frame(adjust(p, a), p.assign(adj_close=[48.51, 49.5, 49.5, 50.0], adj_volume=[2000.0, 2000.0, 2000.0, 3000.0]))


@sample("two symbols, with rows in any order")
def _():
    p = prices([(2, "B", 10, 5), (1, "A", 30, 6), (0, "B", 100, 7), (2, "A", 10, 8)])
    p.index = [4, 4, 0, 1]
    a = actions([(2, "A", "split", 3.0), (1, "B", "split", 10.0)])
    check_frame(adjust(p, a), p.assign(adj_close=[10.0, 10.0, 10.0, 10.0], adj_volume=[5.0, 18.0, 70.0, 8.0]))


@test("actions that haven't happened yet are ignored")
def _():
    p = prices([(0, "A", 100, 1), (1, "A", 100, 1), (5, "B", 7, 1)])
    a = actions([(2, "A", "split", 2.0), (3, "A", "dividend", 5.0)])
    check_eq(adjust(p, a)["adj_close"].tolist(), [100.0, 100.0, 7.0], "adj_close")


@test("actions on or before the first row change nothing")
def _():
    p = prices([(3, "A", 100, 1), (4, "A", 90, 1)])
    a = actions([(3, "A", "dividend", 5.0), (1, "A", "split", 2.0), (4, "Z", "split", 2.0)])
    check_eq(adjust(p, a)["adj_close"].tolist(), [100.0, 90.0], "adj_close")


@test("several ex-dates between two rows")
def _():
    p = prices([(4, "A", 100, 10), (7, "A", 40, 10)])
    a = actions([(5, "A", "dividend", 10.0), (6, "A", "split", 2.0), (7, "A", "dividend", 20.0)])
    check_frame(adjust(p, a), p.assign(adj_close=[100 * 0.9 * 0.5 * 0.8, 40.0], adj_volume=[20.0, 10.0]))


@test("several actions on one date")
def _():
    p = prices([(0, "A", 100, 10), (1, "A", 20, 10)])
    a = actions([(1, "A", "dividend", 10.0), (1, "A", "split", 2.0), (1, "A", "dividend", 30.0), (1, "A", "split", 2.0)])
    check_frame(adjust(p, a), p.assign(adj_close=[15.0, 20.0], adj_volume=[40.0, 10.0]))


@test("empty tables")
def _():
    p = prices([(0, "A", 100, 10)])
    check_frame(adjust(p, actions([])), p.assign(adj_close=[100.0], adj_volume=[10.0]))
    for a in (actions([]), actions([(1, "A", "split", 2.0)])):
        none = prices([])
        check_frame(adjust(none, a), none.assign(adj_close=np.array([], float), adj_volume=np.array([], float)))


@test("random tables match one action at a time, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        spots = [(d, x) for d in range(20) for x in "ABC" if rng.random() < 0.6]
        rng.shuffle(spots)
        p = prices([(int(d), x, rng.uniform(50, 150), rng.integers(1, 999)) for d, x in spots])
        m = int(rng.integers(0, 15))
        kind = rng.choice(["split", "dividend"], m)
        a = actions({"date": rng.integers(-2, 24, m), "symbol": rng.choice(list("ABCD"), m), "kind": kind, "value": np.where(kind == "split", rng.choice([2.0, 0.1, 1.5], m), rng.uniform(0.1, 3, m))})
        p.index = rng.integers(0, 9, len(p))
        p0, a0 = p.copy(deep=True), a.copy(deep=True)
        check_frame(adjust(p, a), slow(p, a), what=f"case {i}")
        check_frame(p, p0, what="prices, which you mustn't change,")
        check_frame(a, a0, what="actions, which you mustn't change,")


@perf("a million prices and 20,000 actions")
def _():
    rng, days, names = np.random.default_rng(2), 1_000, np.array([f"S{i}" for i in range(1_000)])
    n, m = days * len(names), 20_000
    p = prices({"date": np.repeat(np.arange(days), len(names)), "symbol": np.tile(names, days), "close": rng.uniform(50, 150, n), "volume": rng.integers(1, 999, n)})
    kind = rng.choice(["split", "dividend"], m, p=[0.05, 0.95])
    a = actions({"date": rng.integers(0, days, m), "symbol": rng.choice(names, m), "kind": kind, "value": np.where(kind == "split", 2.0, 0.3)})
    ms = best_ms(lambda: adjust(p, a), 1)
    metric("time", ms, "ms")
    check(ms < 15_000, "too slow: this should take a second or two")
