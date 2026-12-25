import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["fill_id", "position"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE fills (fill_id INTEGER PRIMARY KEY, trader TEXT NOT NULL, symbol TEXT NOT NULL, side TEXT NOT NULL, qty INTEGER NOT NULL, filled_at INTEGER NOT NULL)")
    db.executemany("INSERT INTO fills VALUES (?, ?, ?, ?, ?, ?)", rows)
    return db


def expected(rows):
    positions, out = {}, []
    for fill, trader, symbol, side, qty, _ in sorted(rows, key=lambda r: (r[5], r[0])):
        key = trader, symbol
        positions[key] = positions.get(key, 0) + (qty if side == "B" else -qty)
        out.append((fill, positions[key]))
    return sorted(out)


@sample("the example")
def _():
    db = database([(1, "Ann", "ABC", "B", 100, 60), (2, "Ann", "ABC", "S", 30, 60), (3, "Bob", "ABC", "S", 10, 61)])
    check_rows(run_query(db), COLUMNS, [(1, 100), (2, 70), (3, -10)])


@test("no fills")
def _():
    check_rows(run_query(database([])), COLUMNS, [])


@test("ids that don't follow the time")
def _():
    rows = [(1, "Ann", "ABC", "B", 5, 90), (2, "Ann", "ABC", "B", 7, 10)]
    check_rows(run_query(database(rows)), COLUMNS, [(1, 12), (2, 7)])


@test("random fills, with many ties")
def _():
    rng = random.Random(6)
    for i in range(40):
        rows = [(k, rng.choice(["Ann", "Bob"]), rng.choice(["ABC", "XYZ"]), rng.choice("BS"), rng.randint(1, 9), rng.randint(1, 6)) for k in rng.sample(range(500), rng.randint(1, 40))]
        check_rows(run_query(database(rows)), COLUMNS, expected(rows), what=f"case {i}")
