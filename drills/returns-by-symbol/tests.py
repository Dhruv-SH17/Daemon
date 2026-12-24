import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import add_returns

NAN = np.nan


def table(rows):
    """The times are in seconds after 10:00."""
    df = pd.DataFrame(rows, columns=["time", "symbol", "price"]).astype({"time": "int64", "symbol": "str", "price": "float64"})
    df["time"] = pd.to_datetime(pd.Timestamp("2026-01-05 10:00").as_unit("ns").value + df["time"] * 10**9, unit="ns")
    return df


def slow(df):
    rows, last = [NAN] * len(df), {}
    times, symbols, prices = df["time"].tolist(), df["symbol"].tolist(), df["price"].tolist()
    for i in sorted(range(len(df)), key=lambda i: times[i]):
        if symbols[i] in last:
            rows[i] = prices[i] / last[symbols[i]] - 1
        last[symbols[i]] = prices[i]
    return df.assign(ret=np.array(rows, dtype=float))


@sample("the example")
def _():
    df = table([(120, "A", 11), (60, "B", 50), (60, "A", 10), (180, "B", 49)])
    check_frame(add_returns(df), df.assign(ret=[0.1, NAN, NAN, -0.02]))


@test("an index with repeated values")
def _():
    df = table([(3, "A", 12), (1, "A", 10), (2, "A", 11)])
    df.index = [5, 5, 0]
    check_frame(add_returns(df), slow(df))


@test("equal times keep the order of the rows")
def _():
    df = table([(i % 2, "A", 10 + i) for i in range(40)])
    check_frame(add_returns(df), slow(df))


@test("no rows, and one row")
def _():
    check_frame(add_returns(table([])), slow(table([])))
    check_frame(add_returns(table([(1, "A", 5)])), slow(table([(1, "A", 5)])))


@test("random tables match a loop, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        n = int(rng.integers(1, 60))
        df = table({"time": rng.integers(0, 30, n), "symbol": rng.choice(["A", "B", "C"], n), "price": rng.uniform(9, 11, n)})
        df.index = rng.integers(0, 9, n)
        before = df.copy(deep=True)
        check_frame(add_returns(df), slow(df), what=f"case {i}")
        check_frame(df, before, what="df, which you mustn't change,")


@perf("1,000,000 rows")
def _():
    rng, n = np.random.default_rng(2), 1_000_000
    df = table({"time": rng.integers(0, 10**6, n), "symbol": rng.choice([f"S{i}" for i in range(500)], n), "price": rng.uniform(9, 11, n)})
    ms = best_ms(lambda: add_returns(df), 1)
    metric("time", ms, "ms")
    check(ms < 8_000, "too slow: this should take well under a second")
