import numpy as np
import pandas as pd
from harness import best_ms, check, check_frame, metric, perf, sample, test
from solution import time_weighted_spread

NAN = np.nan
START = pd.Timestamp("2026-01-05 10:00:00").as_unit("ns")


def at(seconds): return START + pd.Timedelta(seconds, "s")


def table(rows):
    """The times are in seconds after 10:00."""
    df = pd.DataFrame(rows, columns=["time", "symbol", "bid", "ask"]).astype({"time": "int64", "symbol": "str", "bid": "float64", "ask": "float64"})
    df["time"] = pd.to_datetime(START.value + df["time"] * 10**9, unit="ns")
    return df


def result(values):
    index = pd.Index(sorted(values), dtype="str", name="symbol")
    return pd.Series([values[s] for s in sorted(values)], index=index, name="spread", dtype="float64")


def slow(df, end):
    out = {}
    for symbol in set(df["symbol"]):
        rows = [r for r in df.itertuples(index=False) if r.symbol == symbol]
        top = bottom = 0.0
        for r, until in zip(rows, [r.time for r in rows[1:]] + [end]):
            if r.ask - r.bid == r.ask - r.bid:
                d = (until - r.time).total_seconds()
                top, bottom = top + (r.ask - r.bid) * d, bottom + d
        out[symbol] = top / bottom if bottom else NAN
    return result(out)


@sample("the example")
def _():
    check_frame(time_weighted_spread(table([(0, "A", 10, 10.02), (8, "A", 10, 10.12)]), at(10)), result({"A": 0.04}))


@sample("symbols don't end each other's quotes")
def _():
    df = table([(0, "B", 10, 11), (1, "A", 20, 24), (2, "B", 10, 13), (4, "A", 20, 21)])
    check_frame(time_weighted_spread(df, at(10)), result({"A": (4 * 3 + 6) / 9, "B": (2 + 24) / 10}))


@test("time without a two-sided quote doesn't count")
def _():
    df = table([(0, "A", 10, 11), (2, "A", NAN, 11), (6, "A", 10, 13), (0, "B", NAN, 5)])
    check_frame(time_weighted_spread(df.sort_values("time", kind="stable"), at(10)), result({"A": (2 + 12) / 6, "B": NAN}))


@test("quotes that lasted no time")
def _():
    check_frame(time_weighted_spread(table([(0, "A", 1, 9), (0, "A", 1, 2), (10, "A", 1, 5), (10, "B", 1, 2)]), at(10)), result({"A": 1.0, "B": NAN}))


@test("no quotes")
def _():
    check_frame(time_weighted_spread(table([]), at(10)), result({}))


@test("random quotes match a loop, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        n = int(rng.integers(1, 60))
        bid = rng.uniform(9, 10, n)
        df = table({"time": np.sort(rng.integers(0, 40, n)), "symbol": rng.choice(["A", "B", "C"], n), "bid": bid, "ask": bid + rng.uniform(0, 1, n)})
        df["bid"] = df["bid"].mask(rng.random(n) < 0.1)
        df["ask"] = df["ask"].mask(rng.random(n) < 0.1)
        df.index = rng.permutation(n)
        before = df.copy(deep=True)
        check_frame(time_weighted_spread(df, at(40)), slow(df, at(40)), what=f"case {i}")
        check_frame(df, before, what="quotes, which you mustn't change,")


@perf("1,000,000 quotes for 2,000 symbols")
def _():
    rng, n = np.random.default_rng(2), 1_000_000
    df = table({"time": np.sort(rng.integers(0, 20_000, n)), "symbol": rng.choice([f"S{i}" for i in range(2_000)], n), "bid": np.full(n, 10.0), "ask": rng.uniform(10, 11, n)})
    ms = best_ms(lambda: time_weighted_spread(df, at(20_000)), 1)
    metric("time", ms, "ms")
    check(ms < 8_000, "too slow: this should take well under a second")
