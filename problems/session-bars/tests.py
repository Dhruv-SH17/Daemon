from datetime import datetime, timedelta
from zoneinfo import ZoneInfo

import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import session_bars

NY = ZoneInfo("America/New_York")
COLUMNS = ["open", "high", "low", "close", "volume", "trades"]


def trades(rows):
    """Rows of (UTC time as text or nanoseconds, price, size)."""
    df = pd.DataFrame(rows, columns=["time", "price", "size"]).astype({"price": "float64", "size": "int64"})
    df["time"] = pd.DatetimeIndex(np.array(df["time"].tolist(), dtype="datetime64[ns]")).tz_localize("UTC")
    return df


def bars(rows):
    """Rows of (New York time as text, open, high, low, close, volume, trades)."""
    df = pd.DataFrame(rows, columns=["time", *COLUMNS])
    df = df.astype({c: "float64" for c in COLUMNS[:4]} | {c: "int64" for c in COLUMNS[4:]})
    df["time"] = pd.to_datetime(df["time"]).astype("datetime64[ns]").dt.tz_localize(NY.key)
    return df.set_index("time")


def slow(t, minutes):
    sessions = {}
    for time, price, size in zip([x.to_pydatetime() for x in t["time"]], t["price"], t["size"]):
        local = time.astimezone(NY)
        since = (local.hour * 60 + local.minute - 570) * 60 + local.second + local.microsecond / 1e6
        if 0 <= since <= 390 * 60:
            bar = min(int(since // (minutes * 60)), 390 // minutes - 1)
            sessions.setdefault(local.date(), {}).setdefault(bar, []).append((price, size))
    rows = []
    for date in sorted(sessions):
        close = np.nan
        for k in range(390 // minutes):
            start = datetime(date.year, date.month, date.day, 9, 30) + timedelta(minutes=k * minutes)
            p = [x for x, _ in sessions[date].get(k, [])]
            first, high, low = (p[0], max(p), min(p)) if p else (close,) * 3
            close = p[-1] if p else close
            rows.append((start.isoformat(), first, high, low, close, sum(s for _, s in sessions[date].get(k, [])), len(p)))
    return bars(rows)


@sample("the example")
def _():
    t = trades([("2026-01-05 14:00:00", 9, 10), ("2026-01-05 15:00:00", 10, 100), ("2026-01-05 16:00:00", 12, 50), ("2026-01-05 17:00:00", 11, 25)])
    check_frame(session_bars(t, 195), bars([("2026-01-05 09:30", 10, 12, 10, 11, 175, 3), ("2026-01-05 12:45", 11, 11, 11, 11, 0, 0)]))


@sample("before a session's first trade, there's no price")
def _():
    t = trades([("2026-01-05 15:00:00", 10, 1), ("2026-01-06 19:00:00", 20, 1)])
    nan = np.nan
    check_frame(session_bars(t, 195), bars([("2026-01-05 09:30", 10, 10, 10, 10, 1, 1), ("2026-01-05 12:45", 10, 10, 10, 10, 0, 0),
                                            ("2026-01-06 09:30", nan, nan, nan, nan, 0, 0), ("2026-01-06 12:45", 20, 20, 20, 20, 1, 1)]))


@test("the edges of bars and of the session")
def _():
    t = trades([("2026-01-05 14:29:59.999999999", 1, 1), ("2026-01-05 14:30:00", 2, 1), ("2026-01-05 17:44:59.999999999", 3, 1),
                ("2026-01-05 17:45:00", 4, 1), ("2026-01-05 21:00:00", 5, 7), ("2026-01-05 21:00:00.000000001", 6, 1)])
    check_frame(session_bars(t, 195), bars([("2026-01-05 09:30", 2, 3, 2, 3, 2, 2), ("2026-01-05 12:45", 4, 5, 4, 5, 8, 2)]))


@test("the open moves in UTC when the clocks change")
def _():
    t = trades([("2026-03-06 14:30:00", 1, 1), ("2026-03-09 13:30:00", 2, 1), ("2026-10-30 13:30:00", 3, 1), ("2026-11-02 14:30:00", 4, 1), ("2026-11-02 21:00:00", 5, 1)])
    got = session_bars(t, 390)
    check_eq([str(x) for x in got.index], ["2026-03-06 09:30:00-05:00", "2026-03-09 09:30:00-04:00", "2026-10-30 09:30:00-04:00", "2026-11-02 09:30:00-05:00"], "index")
    check_eq(got["trades"].tolist(), [1, 1, 1, 2], "trades")


@test("sessions on the Sundays when the clocks change")
def _():
    t = trades([("2026-03-08 13:30:00", 1, 1), ("2026-11-01 14:30:00", 2, 1)])
    check_frame(session_bars(t, 130), slow(t, 130))


@test("nothing in any session")
def _():
    check_frame(session_bars(trades([]), 30), bars([]))
    check_frame(session_bars(trades([("2026-01-05 03:00:00", 1, 1)]), 30), bars([]))


@test("random trades match one trade at a time, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    start = pd.Timestamp("2026-03-05", tz="UTC").as_unit("ns").value
    for i in range(40):
        n = int(rng.integers(1, 150))
        at = np.sort(start + rng.integers(0, 6 * 24 * 60 * 2, n) * 30 * 10**9)
        t = trades({"time": at, "price": np.round(rng.uniform(9, 11, n), 2), "size": rng.integers(1, 500, n)})
        t.index = rng.integers(0, 9, n)
        before = t.copy(deep=True)
        minutes = int(rng.choice([1, 5, 30, 65, 390]))
        check_frame(session_bars(t, minutes), slow(t, minutes), what=f"case {i}, minutes = {minutes}")
        check_frame(t, before, what="trades, which you mustn't change,")


@perf("a million trades")
def _():
    rng, n = np.random.default_rng(2), 1_000_000
    at = np.sort(pd.Timestamp("2026-01-05", tz="UTC").as_unit("ns").value + rng.integers(0, 60 * 86_400 * 10**9, n))
    t = trades({"time": at, "price": rng.uniform(9, 11, n), "size": np.ones(n, int)})
    ms = best_ms(lambda: session_bars(t, 1), 1)
    metric("time", ms, "ms")
    check(ms < 10_000, "too slow: this should take well under a second")
