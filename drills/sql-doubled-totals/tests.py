import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["trader", "notional", "fees"]


def database(orders, fills, fees):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE orders (order_id INTEGER PRIMARY KEY, trader TEXT NOT NULL);
        CREATE TABLE fills (fill_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL, price REAL NOT NULL, qty INTEGER NOT NULL);
        CREATE TABLE fees (fee_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL, amount REAL NOT NULL);""")
    db.executemany("INSERT INTO orders VALUES (?, ?)", orders)
    db.executemany("INSERT INTO fills (order_id, price, qty) VALUES (?, ?, ?)", fills)
    db.executemany("INSERT INTO fees (order_id, amount) VALUES (?, ?)", fees)
    return db


def expected(orders, fills, fees):
    trader = dict(orders)
    notional, paid = dict.fromkeys(trader.values(), 0.0), dict.fromkeys(trader.values(), 0.0)
    for k, price, qty in fills:
        notional[trader[k]] += price * qty
    for k, amount in fees:
        paid[trader[k]] += amount
    return [(t, notional[t], paid[t]) for t in sorted(notional)]


@sample("the example")
def _():
    db = database([(1, "Ann")], [(1, 10, 100), (1, 11, 100)], [(1, 1.0), (1, 1.0)])
    check_rows(run_query(db), COLUMNS, [("Ann", 2100.0, 2.0)])


@test("fills without fees, fees without fills, and neither")
def _():
    db = database([(1, "Ann"), (2, "Bob"), (3, "Cy")], [(1, 10, 100), (1, 10, 100)], [(2, 0.5), (2, 0.5)])
    check_rows(run_query(db), COLUMNS, [("Ann", 2000.0, 0), ("Bob", 0, 1.0), ("Cy", 0, 0)])


@test("random orders")
def _():
    rng = random.Random(4)
    for i in range(40):
        orders = [(k, rng.choice(["Ann", "Bob", "Cy"])) for k in range(rng.randint(1, 8))]
        fills = [(rng.choice(orders)[0], rng.randint(8, 12) / 2, 100) for _ in range(rng.randint(0, 15))]
        fees = [(rng.choice(orders)[0], rng.choice([0.5, 1.0])) for _ in range(rng.randint(0, 12))]
        check_rows(run_query(database(orders, fills, fees)), COLUMNS, expected(orders, fills, fees), what=f"case {i}")
