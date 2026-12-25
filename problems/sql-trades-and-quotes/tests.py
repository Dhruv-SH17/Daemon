import random
import sqlite3
import time
from bisect import bisect_right
from harness import check, check_rows, metric, perf, run_query, sample, test

COLUMNS = ["trade_id", "bid", "ask", "from_mid"]


def database(trades, quotes):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE trades (trade_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, ts INTEGER NOT NULL, price REAL NOT NULL);
        CREATE TABLE quotes (quote_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, ts INTEGER NOT NULL, bid REAL NOT NULL, ask REAL NOT NULL);
        CREATE INDEX quotes_by_symbol_time ON quotes (symbol, ts);""")
    db.executemany("INSERT INTO trades VALUES (?, ?, ?, ?)", trades)
    db.executemany("INSERT INTO quotes VALUES (?, ?, ?, ?, ?)", quotes)
    return db


def expected(trades, quotes):
    by_symbol = {}
    for q in sorted(quotes, key=lambda q: (q[2], q[0])):
        by_symbol.setdefault(q[1], []).append(q)
    times = {s: [q[2] for q in qs] for s, qs in by_symbol.items()}
    out = []
    for trade, symbol, ts, price in sorted(trades):
        at = bisect_right(times.get(symbol, []), ts) - 1
        q = by_symbol[symbol][at] if at >= 0 else None
        if q is None or q[2] < ts - 5000:
            out.append((trade, None, None, None))
        else:
            out.append((trade, q[3], q[4], price - (q[3] + q[4]) / 2))
    return out


QUOTES = [(1, "ABC", 1000, 10.0, 10.2), (2, "ABC", 2000, 10.1, 10.3)]


@sample("the example")
def _():
    db = database([(1, "ABC", 1999, 10.2), (2, "ABC", 2000, 10.2), (3, "ABC", 999, 10.0), (4, "ABC", 7001, 10.0)], QUOTES)
    check_rows(run_query(db), COLUMNS, [(1, 10.0, 10.2, 0.1), (2, 10.1, 10.3, 0.0), (3, None, None, None), (4, None, None, None)])


@sample("exactly 5,000 ms old, and another symbol")
def _():
    db = database([(1, "ABC", 7000, 10.2), (2, "XYZ", 2000, 10.2)], QUOTES)
    check_rows(run_query(db), COLUMNS, [(1, 10.1, 10.3, 0.0), (2, None, None, None)])


@test("quotes that share a time, stored in a different order from their times")
def _():
    quotes = [(9, "ABC", 1000, 1.0, 2.0), (4, "ABC", 1500, 3.0, 4.0), (6, "ABC", 1500, 5.0, 6.0)]
    check_rows(run_query(database([(1, "ABC", 1600, 5.0)], quotes)), COLUMNS, [(1, 5.0, 6.0, -0.5)])


@test("no quotes, and no trades")
def _():
    check_rows(run_query(database([(1, "ABC", 5, 1.0)], [])), COLUMNS, [(1, None, None, None)])
    check_rows(run_query(database([], QUOTES)), COLUMNS, [])


@test("random trades")
def _():
    rng = random.Random(5)
    for i in range(40):
        trades = [(k, rng.choice("AB"), rng.randint(0, 40) * 500, 10.0) for k in rng.sample(range(500), rng.randint(1, 30))]
        quotes = []
        for k in rng.sample(range(500), rng.randint(1, 30)):
            bid = rng.randint(80, 100) / 10
            quotes.append((k, rng.choice("AB"), rng.randint(0, 40) * 500, bid, bid + rng.choice([0.1, 0.2])))
        check_rows(run_query(database(trades, quotes)), COLUMNS, expected(trades, quotes), what=f"case {i}")


@perf("20,000 trades and 400,000 quotes")
def _():
    rng = random.Random(6)
    quotes = [(k, f"S{k % 5}", k // 40, 10.0, 10.2 + k % 7 / 10) for k in range(400_000)]
    trades = [(k, f"S{k % 5}", rng.randint(0, 10_000), 10.1) for k in range(20_000)]
    db = database(trades, quotes)
    start = time.perf_counter()
    got = run_query(db)
    ms = (time.perf_counter() - start) * 1000
    check_rows(got, COLUMNS, expected(trades, quotes))
    metric("time", ms, "ms")
    check(ms < 10_000, "too slow: use the index to read one quote for each trade")
