import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["order_id", "filled", "remaining"]


def database(orders, fills):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE orders (order_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, qty INTEGER NOT NULL);
        CREATE TABLE fills (fill_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL REFERENCES orders, qty INTEGER NOT NULL);""")
    db.executemany("INSERT INTO orders VALUES (?, 'ABC', ?)", orders)
    db.executemany("INSERT INTO fills (order_id, qty) VALUES (?, ?)", fills)
    return db


@sample("the example")
def _():
    db = database([(1, 100), (2, 100), (3, 50)], [(1, 60), (2, 30), (1, 40)])
    check_rows(run_query(db), COLUMNS, [(2, 30, 70), (3, 0, 50)])


@test("no orders, and none that are open")
def _():
    check_rows(run_query(database([], [])), COLUMNS, [])
    check_rows(run_query(database([(1, 10)], [(1, 10)])), COLUMNS, [])


@test("random orders")
def _():
    rng = random.Random(3)
    for i in range(30):
        orders = [(k, rng.randint(1, 6) * 100) for k in rng.sample(range(100), rng.randint(1, 20))]
        fills, out = [], []
        for k, qty in sorted(orders):
            filled = 0
            while filled < qty and rng.random() < 0.7:
                fills.append((k, 100))
                filled += 100
            if filled < qty:
                out.append((k, filled, qty - filled))
        rng.shuffle(fills)
        check_rows(run_query(database(orders, fills)), COLUMNS, out, what=f"case {i}")
