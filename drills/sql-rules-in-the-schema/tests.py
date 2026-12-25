import sqlite3
from harness import check, check_eq, fail, run_script, sample, test

ORDER = {"order_id": 1, "client": "ACME", "client_ref": "a1", "side": "B", "qty": 100, "limit_price": 10.5}
FILL = {"fill_id": 1, "order_id": 1, "qty": 10, "price": 10.5}


def database(*orders):
    db = sqlite3.connect(":memory:")
    db.execute("PRAGMA foreign_keys = ON")
    run_script(db)
    db.execute("PRAGMA foreign_keys = ON")
    for o in orders:
        accepts(db, "orders", o)
    return db


def insert(db, table, row):
    db.execute(f"INSERT INTO {table} ({', '.join(row)}) VALUES ({', '.join('?' * len(row))})", list(row.values()))
    db.commit()


def accepts(db, table, row):
    try:
        insert(db, table, row)
    except sqlite3.IntegrityError as e:
        fail(f"{table} refused a good row, {row}: {e}")


def refuses(db, table, row):
    try:
        insert(db, table, row)
    except sqlite3.IntegrityError:
        return db.rollback()
    fail(f"{table} accepted a bad row: {row}")


@sample("good rows are accepted")
def _():
    db = database(ORDER, {**ORDER, "order_id": 2, "client_ref": "a2", "side": "S", "limit_price": None})
    accepts(db, "fills", FILL)
    accepts(db, "fills", {**FILL, "fill_id": 2})


@sample("a quantity of 0 is refused")
def _():
    refuses(database(), "orders", {**ORDER, "qty": 0})
    refuses(database(ORDER), "fills", {**FILL, "qty": 0})


@test("the columns are named and ordered as asked")
def _():
    db = database()
    for table, row in (("orders", ORDER), ("fills", FILL)):
        check_eq([r[1] for r in db.execute(f"PRAGMA table_info({table})")], list(row), f"columns of {table}")


@test("bad orders are refused")
def _():
    db = database()
    for bad in ({"client": None}, {"client_ref": None}, {"side": None}, {"side": "BUY"}, {"side": "b"}, {"qty": None}, {"qty": -5}, {"limit_price": 0}, {"limit_price": -1.0}):
        refuses(db, "orders", {**ORDER, **bad})


@test("bad fills are refused")
def _():
    db = database(ORDER)
    for bad in ({"order_id": None}, {"qty": None}, {"qty": -5}, {"price": None}, {"price": 0}, {"price": -1.0}):
        refuses(db, "fills", {**FILL, **bad})


@test("text in a number's column is refused")
def _():
    db = database(ORDER)
    for bad in ({"qty": "lots"}, {"limit_price": "market"}):
        refuses(db, "orders", {**ORDER, "order_id": 2, "client_ref": "a2", **bad})
    for bad in ({"qty": "lots"}, {"price": "best"}):
        refuses(db, "fills", {**FILL, **bad})


@test("a reference is unique for each client")
def _():
    db = database(ORDER)
    refuses(db, "orders", {**ORDER, "order_id": 2})
    accepts(db, "orders", {**ORDER, "order_id": 2, "client": "ZEN"})
    accepts(db, "orders", {**ORDER, "order_id": 3, "client_ref": "a2"})


@test("a fill needs an order, and protects it")
def _():
    db = database(ORDER)
    refuses(db, "fills", {**FILL, "order_id": 99})
    accepts(db, "fills", FILL)
    try:
        db.execute("DELETE FROM orders WHERE order_id = 1")
        db.commit()
    except sqlite3.IntegrityError:
        return
    check(False, "an order with fills was deleted")
