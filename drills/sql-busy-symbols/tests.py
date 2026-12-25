import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["symbol", "trades", "volume", "vwap"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE trades (trade_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, price REAL NOT NULL, size INTEGER NOT NULL, traded_on TEXT NOT NULL)")
    db.executemany("INSERT INTO trades (symbol, price, size, traded_on) VALUES (?, ?, ?, ?)", rows)
    return db


def expected(rows):
    groups = {}
    for symbol, price, size, day in rows:
        if day == "2026-01-05":
            n, volume, money = groups.get(symbol, (0, 0, 0.0))
            groups[symbol] = n + 1, volume + size, money + price * size
    out = [(s, n, v, m / v) for s, (n, v, m) in groups.items() if v >= 1000]
    return sorted(out, key=lambda r: (-r[2], r[0]))


@sample("the example")
def _():
    db = database([("AAA", 10, 600, "2026-01-05"), ("AAA", 12, 600, "2026-01-05"), ("BBB", 50, 900, "2026-01-05"), ("BBB", 51, 900, "2026-01-06")])
    check_rows(run_query(db), COLUMNS, [("AAA", 2, 1200, 11.0)])


@test("many small trades add up, and exactly 1,000 is enough")
def _():
    rows = [("AAA", 10, 100, "2026-01-05")] * 10 + [("BBB", 10, 999, "2026-01-05")]
    check_rows(run_query(database(rows)), COLUMNS, [("AAA", 10, 1000, 10.0)])


@test("no trades")
def _():
    check_rows(run_query(database([])), COLUMNS, [])


@test("random trades")
def _():
    rng = random.Random(1)
    for i in range(30):
        rows = [(rng.choice("ABCDEFGH"), rng.randint(90, 110) / 10, rng.choice([100, 200, 500]), rng.choice(["2026-01-04", "2026-01-05", "2026-01-06"])) for _ in range(rng.randint(1, 80))]
        check_rows(run_query(database(rows)), COLUMNS, expected(rows), what=f"case {i}")
