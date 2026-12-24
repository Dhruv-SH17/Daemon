from zoneinfo import ZoneInfo

import numpy as np
import pandas as pd
from harness import best_ms, check, check_frame, metric, perf, sample, test
from solution import summary

NAN = np.nan
COLUMNS = {"date": "datetime64[ns]", "symbol": "str", "market_volume": "int64", "market_vwap": "float64",
           "our_volume": "int64", "our_vwap": "float64", "participation": "float64"}


def trades(rows):
    df = pd.DataFrame(rows, columns=["time", "symbol", "price", "size"]).astype({"symbol": "str", "price": "float64", "size": "int64"})
    df["time"] = pd.to_datetime(df["time"], utc=True).astype("datetime64[ns, UTC]")
    return df


def result(rows):
    df = pd.DataFrame(rows, columns=list(COLUMNS))
    df["date"] = pd.to_datetime(df["date"])
    return df.astype(COLUMNS)


def slow(market, fills):
    totals = {}
    for k, table in enumerate((market, fills)):
        for r in table.itertuples(index=False):
            date = r.time.to_pydatetime(warn=False).astimezone(ZoneInfo("America/New_York")).date().isoformat()
            t = totals.setdefault((date, r.symbol), [0, 0.0, 0, 0.0])
            t[2 * k] += r.size
            t[2 * k + 1] += r.price * r.size
    return result([(d, s, v, m / v if v else NAN, w, n / w if w else NAN, w / v if v else NAN) for (d, s), (v, m, w, n) in sorted(totals.items())])


@sample("the example")
def _():
    market = trades([("2026-01-05 15:00", "ABC", 10, 100), ("2026-01-05 16:00", "ABC", 11, 300), ("2026-01-06 02:00", "ABC", 12, 100)])
    fills = trades([("2026-01-05 15:00", "ABC", 10, 50)])
    check_frame(summary(market, fills), result([("2026-01-05", "ABC", 500, 11.0, 50, 10.0, 0.1)]))


@sample("days that only one table has")
def _():
    market = trades([("2026-01-06 15:00", "XYZ", 20, 10), ("2026-01-06 15:00", "ABC", 10, 10)])
    fills = trades([("2026-01-05 15:00", "XYZ", 19, 5)])
    check_frame(summary(market, fills), result([("2026-01-05", "XYZ", 0, NAN, 5, 19, NAN), ("2026-01-06", "ABC", 10, 10, 0, NAN, 0), ("2026-01-06", "XYZ", 10, 20, 0, NAN, 0)]))


@test("the date follows New York's clocks, in winter and in summer")
def _():
    market = trades([("2026-01-06 04:59", "A", 1, 1), ("2026-01-06 05:00", "A", 2, 1), ("2026-07-07 03:59", "A", 3, 1), ("2026-07-07 04:00", "A", 4, 1)])
    check_frame(summary(market, trades([])), slow(market, trades([])))


@test("empty tables")
def _():
    one = trades([("2026-01-05 15:00", "A", 10, 5)])
    check_frame(summary(trades([]), trades([])), result([]))
    check_frame(summary(one, trades([])), result([("2026-01-05", "A", 5, 10, 0, NAN, 0)]))
    check_frame(summary(trades([]), one), result([("2026-01-05", "A", 0, NAN, 5, 10, NAN)]))


@test("random tables match a dictionary of totals, and aren't changed")
def _():
    rng = np.random.default_rng(1)

    def invent(n):
        at = pd.Timestamp("2026-03-06").as_unit("ns").value + rng.integers(0, 5 * 24 * 3600, n) * 10**9
        t = trades({"time": at, "symbol": rng.choice(["A", "BB", "C"], n), "price": rng.uniform(9, 11, n), "size": rng.integers(1, 900, n)})
        t.index = rng.integers(0, 7, n)
        return t
    for i in range(60):
        market, fills = invent(int(rng.integers(0, 40))), invent(int(rng.integers(0, 15)))
        m, f = market.copy(deep=True), fills.copy(deep=True)
        check_frame(summary(market, fills), slow(market, fills), what=f"case {i}")
        check_frame(market, m, what="market, which you mustn't change,")
        check_frame(fills, f, what="fills, which you mustn't change,")


@perf("a million trades in 5,000 symbols")
def _():
    rng, n = np.random.default_rng(2), 1_000_000
    names = np.array([f"S{i}" for i in range(5000)])
    at = pd.Timestamp("2026-01-05").as_unit("ns").value + rng.integers(0, 20 * 86_400, n) * 10**9
    market = trades({"time": at, "symbol": rng.choice(names, n), "price": rng.uniform(9, 11, n), "size": rng.integers(1, 900, n)})
    fills = market.iloc[::50]
    ms = best_ms(lambda: summary(market, fills), 1)

    def groups():  # 2,000 of the 100,000 groups, with a function call for each
        for _, g in market.iloc[:40_000].groupby(market["symbol"].iloc[:40_000].str[:4]):
            np.average(g["price"], weights=g["size"])
    metric("time", ms, "ms")
    metric("a function call for each of about 1,000 groups", best_ms(groups, 1), "ms")
    check(ms < 6_000, "too slow: this should take well under a second")
