import random
import sqlite3
from collections import deque
from harness import check_rows, run_query, sample, test

COLUMNS = ["symbol", "sell_id", "buy_id", "qty", "pnl"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE fills (fill_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, side TEXT NOT NULL, qty INTEGER NOT NULL, price REAL NOT NULL)")
    db.executemany("INSERT INTO fills VALUES (?, ?, ?, ?, ?)", rows)
    return db


def expected(rows):
    lots, out = {}, []
    for fill, symbol, side, qty, price in sorted(rows):
        queue = lots.setdefault(symbol, deque())
        if side == "B":
            queue.append([fill, qty, price])
            continue
        while qty:
            buy = queue[0]
            n = min(qty, buy[1])
            out.append((symbol, fill, buy[0], n, n * (price - buy[2])))
            qty -= n
            buy[1] -= n
            if not buy[1]:
                queue.popleft()
    return sorted(out, key=lambda r: (r[1], r[2]))


@sample("the example")
def _():
    db = database([(1, "ABC", "B", 100, 10), (2, "ABC", "B", 100, 11), (3, "ABC", "S", 150, 12)])
    check_rows(run_query(db), COLUMNS, [("ABC", 3, 1, 100, 200.0), ("ABC", 3, 2, 50, 50.0)])


@sample("one buy closed by two sells, at a loss")
def _():
    db = database([(1, "ABC", "B", 100, 10), (2, "ABC", "S", 40, 9), (3, "ABC", "S", 60, 8)])
    check_rows(run_query(db), COLUMNS, [("ABC", 2, 1, 40, -40.0), ("ABC", 3, 1, 60, -120.0)])


@test("ranges that only touch don't match")
def _():
    db = database([(1, "ABC", "B", 5, 1), (2, "ABC", "S", 5, 2), (3, "ABC", "B", 5, 3), (4, "ABC", "S", 5, 4)])
    check_rows(run_query(db), COLUMNS, [("ABC", 2, 1, 5, 5.0), ("ABC", 4, 3, 5, 5.0)])


@test("symbols are matched separately")
def _():
    rows = [(1, "ABC", "B", 10, 1), (2, "XYZ", "B", 10, 5), (3, "XYZ", "S", 10, 6), (4, "ABC", "S", 5, 2)]
    check_rows(run_query(database(rows)), COLUMNS, expected(rows))


@test("nothing sold, and no fills")
def _():
    check_rows(run_query(database([(1, "ABC", "B", 10, 1)])), COLUMNS, [])
    check_rows(run_query(database([])), COLUMNS, [])


@test("random fills")
def _():
    rng = random.Random(8)
    for i in range(60):
        rows, held = [], {}
        for fill in sorted(rng.sample(range(1, 500), rng.randint(1, 40))):
            s = rng.choice(["ABC", "XYZ"])
            sell = held.get(s, 0) and rng.random() < 0.55
            qty = rng.randint(1, held[s]) if sell else rng.randint(1, 30)
            held[s] = held.get(s, 0) + (-qty if sell else qty)
            rows.append((fill, s, "S" if sell else "B", qty, rng.randint(36, 44) / 4))
        check_rows(run_query(database(rows)), COLUMNS, expected(rows), what=f"case {i}")
