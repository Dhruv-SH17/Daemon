import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["symbol", "minute", "open", "high", "low", "close", "volume"]


def database(session, trades):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE session (first_minute INTEGER NOT NULL, last_minute INTEGER NOT NULL);
        CREATE TABLE trades (trade_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, ts INTEGER NOT NULL, price REAL NOT NULL, size INTEGER NOT NULL);""")
    db.execute("INSERT INTO session VALUES (?, ?)", session)
    db.executemany("INSERT INTO trades VALUES (?, ?, ?, ?, ?)", trades)
    return db


def expected(session, trades):
    first, last = session
    out = []
    for symbol in sorted({t[1] for t in trades}):
        mine = sorted((t for t in trades if t[1] == symbol and first <= t[2] // 60 <= last), key=lambda t: (t[2], t[0]))
        close = None
        for minute in range(first, last + 1):
            prices = [t[3] for t in mine if t[2] // 60 == minute]
            if prices:
                close = prices[-1]
                out.append((symbol, minute, prices[0], max(prices), min(prices), close, sum(t[4] for t in mine if t[2] // 60 == minute)))
            elif close is not None:
                out.append((symbol, minute, close, close, close, close, 0))
    return out


@sample("the example")
def _():
    db = database((570, 573), [(1, "ABC", 34265, 10.0, 100), (2, "ABC", 34270, 10.5, 200)])
    check_rows(run_query(db), COLUMNS, [("ABC", 571, 10.0, 10.5, 10.0, 10.5, 300), ("ABC", 572, 10.5, 10.5, 10.5, 10.5, 0), ("ABC", 573, 10.5, 10.5, 10.5, 10.5, 0)])


@sample("two symbols, and trades outside the session")
def _():
    trades = [(1, "ABC", 59, 1.0, 1), (2, "ABC", 60, 2.0, 1), (3, "XYZ", 179, 3.0, 5), (4, "ABC", 180, 9.0, 1), (5, "OUT", 10, 9.0, 1)]
    db = database((1, 2), trades)
    check_rows(run_query(db), COLUMNS, [("ABC", 1, 2.0, 2.0, 2.0, 2.0, 1), ("ABC", 2, 2.0, 2.0, 2.0, 2.0, 0), ("XYZ", 2, 3.0, 3.0, 3.0, 3.0, 5)])


@test("trades in the same second, stored out of order")
def _():
    trades = [(5, "ABC", 60, 11.0, 1), (3, "ABC", 60, 10.0, 1), (1, "ABC", 61, 9.0, 1), (4, "ABC", 60, 12.0, 1)]
    check_rows(run_query(database((1, 1), trades)), COLUMNS, [("ABC", 1, 10.0, 12.0, 9.0, 9.0, 4)])


@test("holes in the middle take the latest close")
def _():
    trades = [(1, "ABC", 60, 5.0, 1), (2, "ABC", 240, 3.0, 1), (3, "ABC", 420, 4.0, 1)]
    check_rows(run_query(database((0, 9), trades)), COLUMNS, expected((0, 9), trades))


@test("no trades, and a whole day of minutes")
def _():
    check_rows(run_query(database((0, 5), [])), COLUMNS, [])
    trades = [(1, "ABC", 0, 5.0, 1), (2, "ABC", 80_000, 6.0, 2)]
    check_rows(run_query(database((0, 1439), trades)), COLUMNS, expected((0, 1439), trades))


@test("random trades")
def _():
    rng = random.Random(7)
    for i in range(40):
        first = rng.randint(0, 5)
        session = first, first + rng.randint(0, 10)
        trades = [(k, rng.choice("ABC"), rng.randint(0, 16 * 12) * 5, float(rng.randint(1, 20)), rng.randint(1, 9)) for k in rng.sample(range(500), rng.randint(1, 40))]
        check_rows(run_query(database(session, trades)), COLUMNS, expected(session, trades), what=f"case {i}")
