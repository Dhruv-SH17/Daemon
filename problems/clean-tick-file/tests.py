import statistics

import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import clean

T = 1767605400  # 2026-01-05 09:30:00


def frame(rows):
    df = pd.DataFrame(rows, columns=["seq", "time", "symbol", "price", "size"])
    return df.astype({"seq": "int64", "time": "int64", "symbol": "str", "price": "float64", "size": "int64"})


def result(rows):
    """Rows of (time in ns, symbol, price, size, seq)."""
    df = pd.DataFrame(rows, columns=["time", "symbol", "price", "size", "seq"])
    df = df.astype({"time": "int64", "symbol": "str", "price": "float64", "size": "int64", "seq": "int64"})
    df["time"] = pd.to_datetime(df["time"], unit="ns", utc=True)
    return df


def slow(raw):
    """The rules, one row at a time."""
    rows, seen = [], set()
    for r in raw.itertuples(index=False):
        if not isinstance(r.symbol, str) or not r.symbol.strip():
            continue
        symbol, t = r.symbol.strip().upper(), int(r.time)
        t *= 10**9 if t < 10**11 else 10**6 if t < 10**14 else 10**3 if t < 10**17 else 1
        if not (0 < r.price < float("inf")) or r.size <= 0 or (symbol, r.seq) in seen:
            continue
        seen.add((symbol, r.seq))
        rows.append([t, symbol, float(r.price), int(r.size), int(r.seq)])
    rows.sort(key=lambda r: (r[1], r[0], r[4]))
    out = []
    for symbol in sorted({r[1] for r in rows}):
        mine = [r for r in rows if r[1] == symbol]
        median = statistics.median(r[2] for r in mine)
        for r in mine:
            r[2] = r[2] / 100 if r[2] > 50 * median else r[2] * 100 if r[2] < median / 50 else r[2]
        for i, r in enumerate(mine):
            before = [x[2] for x in mine[max(0, i - 5):i]]
            if len(before) < 3 or abs(r[2] - statistics.median(before)) <= 0.1 * statistics.median(before):
                out.append(r)
    return result(out)


def invent(rng, n, symbols):
    """A messy file with n rows."""
    base = rng.uniform(20, 200, len(symbols))
    k = rng.integers(len(symbols), size=n)
    price = np.round(base[k] * np.exp(rng.normal(0, 0.01, n)), 2)
    price *= rng.choice([1, 100, 0.01, 1.3, 0.8], n, p=[0.86, 0.04, 0.03, 0.04, 0.03])
    price[rng.random(n) < 0.02] = np.nan
    price[rng.random(n) < 0.01] = np.inf
    price[rng.random(n) < 0.01] = 0
    t = T * 10**9 + rng.integers(0, 60 * 10**9, n)
    name = np.array(symbols, dtype=object)[k]
    looks = rng.integers(0, 12, n)
    name = [None if a == 0 and b < 0.3 else "  " if a == 1 and b < 0.3 else " " + s.lower() if a == 2 else s + "  " if a == 3 else s
            for s, a, b in zip(name, looks, rng.random(n))]
    return frame({"seq": rng.integers(0, max(1, n * 2), n), "time": t // rng.choice([1, 10**3, 10**6, 10**9], n), "symbol": name,
                  "price": price, "size": rng.integers(-1, 30, n) * 100})


@sample("the example")
def _():
    raw = frame([(2, T + 1, " abc", 10.1, 100), (1, T * 1000 + 500, "ABC", 10.0, 200), (1, T * 1000 + 500, "ABC", 10.0, 200),
                 (3, T + 2, "ABC", 1020.0, 50), (4, T + 3, "ABC", -1.0, 50)])
    check_frame(clean(raw), result([(T * 10**9 + 5 * 10**8, "ABC", 10.0, 200, 1), ((T + 1) * 10**9, "ABC", 10.1, 100, 2), ((T + 2) * 10**9, "ABC", 10.2, 50, 3)]))


@sample("a bad print is dropped, but still counts for the rows after it")
def _():
    raw = frame([(i, T + i, "XYZ", p, 1) for i, p in enumerate([100.0, 100.0, 100.0, 120.0, 100.0])])
    check_eq(clean(raw)["seq"].tolist(), [0, 1, 2, 4], "seq")


@test("every unit of time, to the nanosecond")
def _():
    ns = T * 10**9 + 123_456_789
    raw = frame([(1, ns // 10**9, "A", 10, 1), (2, ns // 10**6, "A", 10, 1), (3, ns // 10**3, "A", 10, 1), (4, ns, "A", 10, 1),
                 (5, 10**9, "B", 10, 1), (6, 4 * 10**9, "B", 10, 1)])
    got = clean(raw)
    check_eq(str(got["time"].dtype), "datetime64[ns, UTC]", "the dtype of time")
    check_eq(got["time"].astype("int64").tolist(), [T * 10**9, T * 10**9 + 123 * 10**6, T * 10**9 + 123_456 * 10**3, ns, 10**18, 4 * 10**18], "time in ns")


@test("the first duplicate in the file is kept, unless an earlier rule dropped it")
def _():
    raw = frame([(1, T + 9, "A", 10.0, 1), (1, T, "a ", 11.0, 2), (2, T, "A", np.nan, 3), (2, T + 1, "A", 10.5, 4), (1, T, "B", 12.0, 5)])
    check_frame(clean(raw), result([((T + 1) * 10**9, "A", 10.5, 4, 2), ((T + 9) * 10**9, "A", 10.0, 1, 1), (T * 10**9, "B", 12.0, 5, 1)]))


@test("exactly 50 times, and exactly 10%, are allowed")
def _():
    raw = frame([(i, T + i, "A", p, 1) for i, p in enumerate([2.0, 2.0, 2.0, 2.0, 100.0])])
    check_eq(clean(raw)["price"].tolist(), [2.0] * 4, "a price at 50 times the median isn't changed, and is then a bad print:")
    raw = frame([(i, T + i, "A", p, 1) for i, p in enumerate([1000.0, 1000.0, 1000.0, 1100.0, 900.0])])
    check_eq(clean(raw)["price"].tolist(), [1000.0, 1000.0, 1000.0, 1100.0, 900.0], "price")


@test("rows of one symbol are never compared with another's")
def _():
    raw = frame([(i, T + i, s, p, 1) for i, (s, p) in enumerate([("A", 10.0)] * 5 + [("B", 500.0)] * 5)])
    check_eq(len(clean(raw)), 10, "rows")


@test("empty files, and files where nothing is left")
def _():
    check_frame(clean(frame([])), result([]))
    check_frame(clean(frame([(1, T, None, 5.0, 1), (2, T, " ", 5.0, 1), (3, T, "A", 5.0, 0)])), result([]))


@test("random files match one row at a time, and the input isn't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(40):
        raw = invent(rng, int(rng.integers(1, 200)), ["ABC", "XYZ", "Q"][:int(rng.integers(1, 4))])
        raw.index = rng.integers(0, 5, len(raw))
        before = raw.copy(deep=True)
        check_frame(clean(raw), slow(raw), what=f"file {i}")
        check_frame(raw, before, what="raw, which you mustn't change,")


@perf("a million rows")
def _():
    rng = np.random.default_rng(2)
    raw = invent(rng, 20_000, [f"S{i}" for i in range(50)])

    row_ms = best_ms(lambda: slow(raw), 1)
    big = pd.concat([raw.assign(seq=raw["seq"] + i * 40_000) for i in range(50)], ignore_index=True)
    ms = best_ms(lambda: clean(big), 1)
    metric("yours, for 1,000,000 rows", ms, "ms")
    metric("one row at a time, for 20,000 rows", row_ms, "ms")
    check(ms < 15_000, "too slow: this should take a second or two")
