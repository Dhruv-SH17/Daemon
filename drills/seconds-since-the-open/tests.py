from zoneinfo import ZoneInfo

import numpy as np
import pandas as pd
from harness import check, check_frame, sample, test
from solution import seconds_since_open


def times(texts, unit="ns", name="time"):
    return pd.Series(pd.DatetimeIndex(np.array(texts, dtype="datetime64[ns]")).as_unit(unit).tz_localize("UTC"), name=name)


def slow(time):
    out = []
    for t in time:
        if t is pd.NaT:
            out.append(np.nan)
        else:
            x = t.to_pydatetime(warn=False).astimezone(ZoneInfo("America/New_York"))
            out.append((x.hour * 60 + x.minute - 570) * 60 + x.second + x.microsecond / 1e6)
    return pd.Series(out, index=time.index, name=time.name, dtype="float64")


def same(time, what="result"):
    check_frame(seconds_since_open(time), slow(time), tolerance=1e-6, what=what)


@sample("the example")
def _():
    t = times(["2026-01-05T14:30:01.5", "2026-07-06T13:29:00"])
    check_frame(seconds_since_open(t), pd.Series([1.5, -60.0], name="time"), tolerance=1e-6)


@sample("every unit gives seconds")
def _():
    for unit in ("s", "ms", "us", "ns"):
        same(times(["2026-01-05T14:31:00", "2026-07-06T20:00:00"], unit), f"unit {unit}")


@test("the days when the clocks change")
def _():
    same(times(["2026-03-08T13:30:00", "2026-11-01T14:30:00", "2026-03-06T14:30:00", "2026-03-09T13:30:00", "2026-11-02T14:30:00"]))


@test("evenings, when the date in UTC is already the next one")
def _():
    same(times(["2026-01-06T00:59:00", "2026-07-06T23:59:00"]))


@test("missing times, no times, and another index")
def _():
    same(times(["NaT", "2026-01-05T15:00:00"]))
    same(times([]))
    t = times(["2026-01-05T15:00:00", "2026-01-05T16:00:00"], "us", "sent")
    t.index = [3, 3]
    before = t.copy(deep=True)
    same(t)
    check_frame(t, before, what="time, which you mustn't change,")


@test("random times match one at a time")
def _():
    rng = np.random.default_rng(1)
    day = pd.Timestamp("2026-01-01T09:00").value // 1000  # `value` is always in nanoseconds
    t = day + rng.integers(0, 365, 2000) * 86_400 * 10**6 + rng.integers(0, 14 * 3600 * 10**6, 2000)
    same(pd.Series(pd.to_datetime(t, unit="us", utc=True), name="time"))
