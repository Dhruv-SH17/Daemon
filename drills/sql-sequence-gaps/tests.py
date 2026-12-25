import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["channel", "first_missing", "last_missing"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE messages (channel INTEGER NOT NULL, seq INTEGER NOT NULL, PRIMARY KEY (channel, seq))")
    db.executemany("INSERT INTO messages VALUES (?, ?)", rows)
    return db


@sample("the example")
def _():
    check_rows(run_query(database([(1, s) for s in (5, 6, 9, 10, 12)])), COLUMNS, [(1, 7, 8), (1, 11, 11)])


@test("nothing missing, one message, and no messages")
def _():
    check_rows(run_query(database([(1, 1), (1, 2), (2, 9)])), COLUMNS, [])
    check_rows(run_query(database([])), COLUMNS, [])


@test("a huge gap")
def _():
    check_rows(run_query(database([(3, 1), (3, 2_000_000_000)])), COLUMNS, [(3, 2, 1_999_999_999)])


@test("random channels")
def _():
    rng = random.Random(7)
    for i in range(30):
        rows, out = [], []
        for channel in range(1, rng.randint(2, 5)):
            got = sorted(rng.sample(range(channel * 10, channel * 10 + 40), rng.randint(1, 30)))
            rows += [(channel, s) for s in got]
            out += [(channel, a + 1, b - 1) for a, b in zip(got, got[1:]) if b > a + 1]
        rng.shuffle(rows)
        check_rows(run_query(database(rows)), COLUMNS, out, what=f"case {i}")
