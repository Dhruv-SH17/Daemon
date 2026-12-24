import math

import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import ewm_volatility

NAN = np.nan


def s(x): return pd.Timedelta(x, "s")


def series(seconds, prices, unit="ns", tz=None):
    ns = pd.Timestamp("2026-01-05 14:30").as_unit("ns").value + (np.asarray(seconds, float) * 1e9).round().astype("int64")
    index = pd.DatetimeIndex(np.asarray(ns, "datetime64[ns]")).as_unit(unit)
    return pd.Series(np.asarray(prices, float), index=index.tz_localize(tz) if tz else index, name="mid")


def slow(prices, halflife, max_gap, horizon):
    """Adds up all the weights for each row."""
    out, moves, last = [], [], None
    for t, p in zip(prices.index.as_unit("ns").asi8.tolist(), prices.tolist()):
        if not math.isnan(p):
            if last and t - last[0] <= max_gap.as_unit("ns").value:
                moves.append((t, math.log(p / last[1]) ** 2, (t - last[0]) / 1e9))
            last = (t, p)
        top = bottom = 0.0
        for end, square, d in moves:  # measured from the last move, which gives the same ratio
            w = 0.5 ** ((moves[-1][0] - end) / 1e9 / halflife.total_seconds())
            top, bottom = top + w * square, bottom + w * d
        out.append(math.sqrt(top / bottom * horizon.total_seconds()) if bottom > 0 else NAN)
    return pd.Series(out, index=prices.index, name=prices.name, dtype="float64")


def same(got, expected, what="result"):
    check(isinstance(got, pd.Series), f"{what} must be a Series")
    check_eq(len(got), len(expected), f"the length of {what}")
    bad = np.flatnonzero(~np.isclose(got.to_numpy(float), expected.to_numpy(), rtol=1e-6, atol=1e-12, equal_nan=True))
    if len(bad):
        i = bad[0]
        check(False, f"{what}, row {i} | expected {expected.iloc[i]}, got {got.iloc[i]} ({len(bad)} of {len(got)} differ)")
    check_frame(got, expected, tolerance=1e-5, what=what)


@sample("the example")
def _():
    r = math.log(1.01) ** 2
    expected = series([0, 10, 20, 1000], [NAN, math.sqrt(r / 10), math.sqrt(0.5 * r / 15), math.sqrt(0.5 * r / 15)])
    same(ewm_volatility(series([0, 10, 20, 1000], [100, 101, 101, 150]), s(10), s(60), s(1)), expected)


@sample("a missing price joins two moves into one")
def _():
    r = math.log(1.02) ** 2
    same(ewm_volatility(series([0, 5, 10], [100, NAN, 102]), s(10), s(60), s(90)), series([0, 5, 10], [NAN, NAN, math.sqrt(r / 10 * 90)]))


@test("repeated times")
def _():
    p = series([0, 0, 0, 4, 4, 9], [100, 101, 100, 102, 101, 101])
    same(ewm_volatility(p, s(3), s(60), s(1)), slow(p, s(3), s(60), s(1)))


@test("a move of exactly max_gap stays, and one nanosecond more is left out")
def _():
    p = series([0, 5, 10], [100, 101, 103])
    same(ewm_volatility(p, s(3), s(5), s(1)), slow(p, s(3), s(5), s(1)))
    p.index = p.index + pd.to_timedelta([0, 1, 1], "ns")
    same(ewm_volatility(p, s(3), s(5), s(1)), slow(p, s(3), s(5), s(1)))


@test("empty, all missing, one price, and only long gaps")
def _():
    for p in (series([], []), series([1, 2], [NAN, NAN]), series([1], [5]), series([0, 100, 200], [5, 6, 7])):
        same(ewm_volatility(p, s(3), s(5), s(1)), slow(p, s(3), s(5), s(1)))


@test("indexes with other units and a time zone")
def _():
    for unit, tz in (("s", None), ("ms", "UTC"), ("us", "America/New_York"), ("ns", "Asia/Tokyo")):
        p = series([0, 1, 3, 8, 9], [100, 101, 100.5, 102, 101], unit, tz)
        same(ewm_volatility(p, s(2.5), s(60), s(60)), slow(p, s(2.5), s(60), s(60)), f"unit {unit}")


@test("random prices match a full sum, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        n = int(rng.integers(1, 80))
        gaps = rng.choice([0 if i % 2 else 0.01, 0.001, 0.5, 2, 30], n) * rng.integers(1, 4, n)
        p = series(gaps.cumsum(), 100 * np.exp(rng.normal(0, 0.001, n).cumsum()))
        p = p.mask(rng.random(n) < 0.15)
        before = p.copy(deep=True)
        args = s(float(rng.choice([20, 1000] if i % 2 else [0.1, 5, 1000]))), s(float(rng.choice([1, 45, 1e6]))), s(float(rng.choice([1, 23_400])))
        same(ewm_volatility(p, *args), slow(p, *args), f"case {i}")
        check_frame(p, before, what="prices, which you mustn't change,")


@test("millions of half-lives")
def _():
    n = 2000
    rng = np.random.default_rng(3)
    p = series(np.arange(n) * 5_000.0, 100 * np.exp(rng.normal(0, 0.001, n).cumsum()))
    same(ewm_volatility(p, s(2), s(1e5), s(1)), slow(p, s(2), s(1e5), s(1)))
    p = series(np.arange(n) * 50.0, 100 * np.exp(rng.normal(0, 0.001, n).cumsum()))
    same(ewm_volatility(p, s(20), s(1e5), s(1)), slow(p, s(20), s(1e5), s(1)))


@perf("a million prices")
def _():
    rng, n = np.random.default_rng(2), 1_000_000
    p = series(rng.exponential(0.05, n).cumsum(), 100 * np.exp(rng.normal(0, 1e-5, n).cumsum()))
    ms = best_ms(lambda: ewm_volatility(p, s(60), s(60), s(1)), 2)
    metric("time", ms, "ms")
    check(ms < 10_000, "too slow: this should take well under a second")
