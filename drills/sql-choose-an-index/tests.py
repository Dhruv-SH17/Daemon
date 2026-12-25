import sqlite3
from harness import check, check_eq, run_script, sample, test

QUERY = "SELECT ts, price FROM trades WHERE symbol = ? AND ts >= ? AND ts < ? ORDER BY ts"


def database():
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE trades (trade_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, ts INTEGER NOT NULL, price REAL NOT NULL, size INTEGER NOT NULL)")
    db.executemany("INSERT INTO trades (symbol, ts, price, size) VALUES (?, ?, ?, 100)", [("ABCD"[i % 4], i * 7 % 1000, i / 10) for i in range(4000)])
    run_script(db)
    return db


def plan(db):
    return "; ".join(r[3] for r in db.execute("EXPLAIN QUERY PLAN " + QUERY, ("A", 1, 9)))


@sample("the query searches by symbol and time")
def _():
    p = plan(database())
    check("SEARCH" in p and "symbol=? AND ts>? AND ts<?" in p, f"the plan is: {p}")


@sample("it doesn't sort")
def _():
    p = plan(database())
    check("INDEX" in p and "TEMP B-TREE" not in p, f"the plan is: {p}")


@test("it's answered from the index alone")
def _():
    p = plan(database())
    check("COVERING INDEX" in p, f"the plan is: {p}")


@test("one index, with only the columns the query uses")
def _():
    db = database()
    names = [r[1] for r in db.execute("PRAGMA index_list(trades)")]
    check_eq(len(names), 1, "number of indexes")
    columns = {r[2] for r in db.execute("SELECT * FROM pragma_index_info(?)", names)}
    check_eq(sorted(map(str, columns)), ["price", "symbol", "ts"], "columns in the index")


@test("the results are still right")
def _():
    db = database()
    rows = db.execute(QUERY, ("A", 100, 200)).fetchall()
    all_rows = db.execute("SELECT symbol, ts, price FROM trades NOT INDEXED").fetchall()
    check_eq(sorted(rows), sorted((t, p) for s, t, p in all_rows if s == "A" and 100 <= t < 200))
