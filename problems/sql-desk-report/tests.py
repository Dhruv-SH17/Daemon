import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["desk", "orders", "complete", "fill_rate", "notional", "top_trader"]


def database(traders, orders, fills):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE traders (trader_id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, desk TEXT NOT NULL);
        CREATE TABLE orders (order_id INTEGER PRIMARY KEY, trader_id INTEGER NOT NULL REFERENCES traders, qty INTEGER NOT NULL, placed_at TEXT NOT NULL);
        CREATE TABLE fills (fill_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL REFERENCES orders, price REAL NOT NULL, qty INTEGER NOT NULL);""")
    db.executemany("INSERT INTO traders VALUES (?, ?, ?)", traders)
    db.executemany("INSERT INTO orders VALUES (?, ?, ?, ?)", orders)
    db.executemany("INSERT INTO fills (order_id, price, qty) VALUES (?, ?, ?)", fills)
    return db


def expected(traders, orders, fills):
    out = []
    for desk in sorted({t[2] for t in traders}):
        people = {t[0]: t[1] for t in traders if t[2] == desk}
        mine = {o[0]: o for o in orders if o[1] in people and o[3][:10] == "2026-01-05"}
        filled, money = dict.fromkeys(mine, 0), dict.fromkeys(people.values(), 0.0)
        for k, price, qty in fills:
            if k in mine:
                filled[k] += qty
                money[people[mine[k][1]]] += price * qty
        ordered, total = sum(o[2] for o in mine.values()), sum(money.values())
        top = min(money, key=lambda n: (-money[n], n)) if total else None
        out.append((desk, len(mine), sum(filled[k] == o[2] for k, o in mine.items()), sum(filled.values()) / ordered if ordered else None, total, top))
    return sorted(out, key=lambda r: (-r[4], r[0]))


@sample("the example")
def _():
    db = database([(1, "Ann", "Rates"), (2, "Bob", "Rates"), (3, "Cy", "Index")],
                  [(1, 1, 100, "2026-01-05 09:30:00"), (2, 2, 100, "2026-01-05 10:00:00")], [(1, 10, 60), (1, 11, 40)])
    check_rows(run_query(db), COLUMNS, [("Rates", 2, 1, 0.5, 1040.0, "Ann"), ("Index", 0, 0, None, 0, None)])


@sample("orders from other days don't count")
def _():
    db = database([(1, "Ann", "Rates")], [(1, 1, 10, "2026-01-04 23:59:59"), (2, 1, 20, "2026-01-05 23:59:59"), (3, 1, 40, "2026-01-06 00:00:00")],
                  [(1, 1, 10), (2, 1, 20), (3, 1, 40)])
    check_rows(run_query(db), COLUMNS, [("Rates", 1, 1, 1.0, 20.0, "Ann")])


@test("a tie for top trader")
def _():
    db = database([(1, "Zoe", "Rates"), (2, "Bob", "Rates")], [(1, 1, 10, "2026-01-05 09:30:00"), (2, 2, 10, "2026-01-05 09:30:00")], [(1, 5, 10), (2, 5, 10)])
    check_rows(run_query(db), COLUMNS, [("Rates", 2, 2, 1.0, 100.0, "Bob")])


@test("orders with no fills on the whole desk")
def _():
    db = database([(1, "Ann", "Rates"), (2, "Bob", "FX")], [(1, 1, 10, "2026-01-05 09:30:00")], [])
    check_rows(run_query(db), COLUMNS, [("FX", 0, 0, None, 0, None), ("Rates", 1, 0, 0.0, 0, None)])


@test("empty tables")
def _():
    check_rows(run_query(database([], [], [])), COLUMNS, [])


@test("random days")
def _():
    rng = random.Random(1)
    for i in range(40):
        traders = [(k, f"T{k:02}", rng.choice(["Rates", "Index", "FX"])) for k in range(1, rng.randint(2, 9))]
        orders = [(k, rng.choice(traders)[0], rng.randint(1, 5) * 100, f"2026-01-0{rng.choice([4, 5, 5, 5, 6])} 1{rng.randint(0, 9)}:00:00") for k in range(rng.randint(0, 25))]
        fills = []
        for k, _, qty, _ in orders:
            left = qty
            while left and rng.random() < 0.75:
                fills.append((k, rng.randint(20, 60) / 4, 100))
                left -= 100
        check_rows(run_query(database(traders, orders, fills)), COLUMNS, expected(traders, orders, fills), what=f"case {i}")
