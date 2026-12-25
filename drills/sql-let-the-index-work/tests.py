import random
import sqlite3
from harness import check, check_rows, query_plan, run_query, sample, test

COLUMNS = ["order_id", "placed_at", "qty"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE orders (order_id INTEGER PRIMARY KEY, client TEXT NOT NULL, placed_at TEXT NOT NULL, qty INTEGER NOT NULL);
        CREATE INDEX orders_by_client_time ON orders (client, placed_at);""")
    db.executemany("INSERT INTO orders VALUES (?, ?, ?, ?)", rows)
    return db


def expected(rows):
    return [(k, at, q) for k, c, at, q in sorted(rows, key=lambda r: (r[2], r[0])) if c == "ACME" and at[:7] == "2026-01"]


@sample("only January's orders")
def _():
    rows = [(1, "ACME", "2025-12-31 16:00:00", 5), (2, "ACME", "2026-01-05 09:30:00", 6), (3, "ZEN", "2026-01-05 09:30:00", 7)]
    check_rows(run_query(database(rows)), COLUMNS, expected(rows))


@sample("the plan searches by client and time")
def _():
    p = "; ".join(query_plan(database([])))
    check("client=? AND placed_at>? AND placed_at<?" in p, f"the plan is: {p}")


@test("the first and last seconds of the month")
def _():
    times = ["2025-12-31 23:59:59", "2026-01-01 00:00:00", "2026-01-31 00:00:00", "2026-01-31 23:59:59", "2026-02-01 00:00:00", "2025-01-15 12:00:00"]
    rows = [(i, "ACME", at, 1) for i, at in enumerate(times)]
    check_rows(run_query(database(rows)), COLUMNS, expected(rows))


@test("random orders")
def _():
    rng = random.Random(8)
    rows = [(k, rng.choice(["ACME", "ZEN"]), f"{rng.choice([2025, 2026])}-{rng.randint(1, 2):02}-{rng.randint(1, 28):02} {rng.randint(0, 23):02}:00:00", k) for k in range(2000)]
    check_rows(run_query(database(rows)), COLUMNS, expected(rows))
