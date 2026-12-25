import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["symbol", "bid", "ask"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE quotes (quote_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, ts INTEGER NOT NULL, bid REAL, ask REAL)")
    db.executemany("INSERT INTO quotes VALUES (?, ?, ?, ?, ?)", rows)
    return db


@sample("the example")
def _():
    db = database([(1, "ABC", 1000, 10.0, 10.2), (2, "ABC", 2000, 10.1, 10.3), (3, "ABC", 2000, 10.1, None), (4, "ABC", 1500, 9.9, 10.1)])
    check_rows(run_query(db), COLUMNS, [("ABC", 10.1, None)])


@test("no quotes")
def _():
    check_rows(run_query(database([])), COLUMNS, [])


@test("random quotes, with many ties")
def _():
    rng = random.Random(5)
    for i in range(40):
        rows = [(k, rng.choice("ABCD"), rng.randint(1, 6), rng.choice([None, 9.0, 10.0]), rng.randint(20, 40) / 2) for k in rng.sample(range(500), rng.randint(1, 40))]
        best = {}
        for r in rows:
            if r[1] not in best or (r[2], r[0]) > (best[r[1]][2], best[r[1]][0]):
                best[r[1]] = r
        check_rows(run_query(database(rows)), COLUMNS, [(s, best[s][3], best[s][4]) for s in sorted(best)], what=f"case {i}")
