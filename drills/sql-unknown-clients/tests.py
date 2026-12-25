import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["orders", "priced", "avg_limit", "market_share"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE orders (order_id INTEGER PRIMARY KEY, client TEXT, qty INTEGER NOT NULL, limit_price REAL)")
    db.executemany("INSERT INTO orders (client, qty, limit_price) VALUES (?, 100, ?)", rows)
    return db


def expected(rows):
    prices = [p for c, p in rows if c != "ACME"]
    priced = [p for p in prices if p is not None]
    return [(len(prices), len(priced), sum(priced) / len(priced) if priced else None, (len(prices) - len(priced)) / len(prices) if prices else None)]


@sample("the example")
def _():
    db = database([("ACME", 10), (None, 20), ("ZEN", None), ("ZEN", 40), (None, None)])
    check_rows(run_query(db), COLUMNS, [(4, 2, 30.0, 0.5)])


@test("only market orders")
def _():
    check_rows(run_query(database([("ZEN", None), (None, None)])), COLUMNS, [(2, 0, None, 1.0)])


@test("no orders, and none that count")
def _():
    check_rows(run_query(database([])), COLUMNS, [(0, 0, None, None)])
    check_rows(run_query(database([("ACME", 5)])), COLUMNS, [(0, 0, None, None)])


@test("random orders")
def _():
    rng = random.Random(2)
    for i in range(40):
        rows = [(rng.choice(["ACME", "ZEN", "YAK", None]), rng.choice([None, 10.0, 20.0, 25.0])) for _ in range(rng.randint(1, 20))]
        check_rows(run_query(database(rows)), COLUMNS, expected(rows), what=f"case {i}")
