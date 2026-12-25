import random
import sqlite3
from harness import check, check_eq, run_script, sample, test


def database(positions, fills):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE positions (symbol TEXT PRIMARY KEY, qty INTEGER NOT NULL, updated_at INTEGER NOT NULL);
        CREATE TABLE new_fills (fill_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, side TEXT NOT NULL, qty INTEGER NOT NULL, filled_at INTEGER NOT NULL);""")
    db.executemany("INSERT INTO positions VALUES (?, ?, ?)", positions)
    add(db, fills)
    return db


def add(db, fills):
    db.executemany("INSERT INTO new_fills (symbol, side, qty, filled_at) VALUES (?, ?, ?, ?)", fills)
    db.commit()


def state(db):
    return db.execute("SELECT * FROM positions ORDER BY symbol").fetchall(), db.execute("SELECT count(*) FROM new_fills").fetchone()[0]


def run(db):
    run_script(db)
    check(not db.in_transaction, "the script left a transaction open")


@sample("the example")
def _():
    db = database([("ABC", 100, 5)], [("ABC", "B", 50, 10), ("ABC", "S", 20, 12), ("XYZ", "B", 10, 11)])
    run(db)
    check_eq(state(db), ([("ABC", 130, 12), ("XYZ", 10, 11)], 0), "positions, and how many fills are left")


@test("running it again changes nothing")
def _():
    db = database([("ABC", 100, 5)], [("ABC", "B", 50, 10)])
    run(db)
    run(db)
    check_eq(state(db), ([("ABC", 150, 10)], 0), "positions, and how many fills are left")


@test("a position of 0 is kept, and other symbols are left alone")
def _():
    db = database([("ABC", 100, 5), ("OLD", 7, 1)], [("ABC", "S", 100, 9)])
    run(db)
    check_eq(state(db), ([("ABC", 0, 9), ("OLD", 7, 1)], 0), "positions, and how many fills are left")


def fails_on(event):
    db = database([("ABC", 100, 5)], [("ABC", "B", 50, 10), ("XYZ", "B", 1, 10)])
    before = state(db)
    db.execute(f"CREATE TRIGGER broken BEFORE {event} BEGIN SELECT RAISE(ABORT, 'the disk is full'); END")
    db.commit()
    error = run_script(db, may_fail=True)
    check(error is not None, "a statement failed, but the script carried on")
    if db.in_transaction:
        db.rollback()
    check_eq(state(db), before, f"after {event.split(' ')[0]} failed and was rolled back, positions and fills left")


@test("nothing changes if removing the fills fails")
def _():
    fails_on("DELETE ON new_fills")


@test("nothing changes if updating a position fails")
def _():
    fails_on("UPDATE ON positions")


@test("random batches")
def _():
    rng = random.Random(9)
    db, want, now = database([], []), {}, 0
    for i in range(40):
        fills = []
        for _ in range(rng.randint(0, 12)):
            now += rng.randint(0, 2)
            s, side, qty = rng.choice("ABCDE"), rng.choice("BS"), rng.randint(1, 99)
            fills.append((s, side, qty, now))
            want[s] = want.get(s, (0, 0))[0] + (qty if side == "B" else -qty), now
        add(db, fills)
        run(db)
        check_eq(state(db), ([(s, *want[s]) for s in sorted(want)], 0), f"after batch {i}, positions and fills left")
