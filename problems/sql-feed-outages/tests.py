import random
import sqlite3
import time
from harness import check, check_rows, metric, perf, run_query, sample, test

COLUMNS = ["feed", "session", "started", "ended", "beats", "down_before"]


def database(rows):
    db = sqlite3.connect(":memory:")
    db.execute("CREATE TABLE heartbeats (feed TEXT NOT NULL, ts INTEGER NOT NULL)")
    db.executemany("INSERT INTO heartbeats VALUES (?, ?)", rows)
    return db


def expected(rows):
    out = []
    for feed, ts in sorted(rows):
        if not out or out[-1][0] != feed:
            out.append([feed, 1, ts, ts, 1, None])
        elif ts - out[-1][3] > 10:
            out.append([feed, out[-1][1] + 1, ts, ts, 1, ts - out[-1][3]])
        else:
            out[-1][3] = ts
            out[-1][4] += 1
    return out


@sample("the example")
def _():
    check_rows(run_query(database([("A", t) for t in (100, 105, 115, 126, 130)])), COLUMNS, [("A", 1, 100, 115, 3, None), ("A", 2, 126, 130, 2, 11)])


@sample("two feeds, stored out of order")
def _():
    check_rows(run_query(database([("B", 50), ("A", 40), ("B", 20), ("A", 35)])), COLUMNS, [("A", 1, 35, 40, 2, None), ("B", 1, 20, 20, 1, None), ("B", 2, 50, 50, 1, 30)])


@test("the same heartbeat twice")
def _():
    rows = [("A", 5), ("A", 5), ("A", 30), ("A", 30), ("A", 30)]
    check_rows(run_query(database(rows)), COLUMNS, [("A", 1, 5, 5, 2, None), ("A", 2, 30, 30, 3, 25)])


@test("no heartbeats")
def _():
    check_rows(run_query(database([])), COLUMNS, [])


@test("random heartbeats")
def _():
    rng = random.Random(3)
    for i in range(40):
        rows = []
        for feed in "ABC"[:rng.randint(1, 3)]:
            ts = rng.randint(0, 50)
            for _ in range(rng.randint(1, 25)):
                rows.append((feed, ts))
                ts += rng.choice([0, 1, 5, 9, 10, 11, 12, 60])
        rng.shuffle(rows)
        check_rows(run_query(database(rows)), COLUMNS, expected(rows), what=f"case {i}")


@perf("200,000 heartbeats")
def _():
    rng = random.Random(4)
    rows, clock = [], dict.fromkeys("ABCD", 0)
    for _ in range(200_000):
        feed = rng.choice("ABCD")
        clock[feed] += rng.choice([3, 5, 5, 5, 10, 11])
        rows.append((feed, clock[feed]))
    db = database(rows)
    start = time.perf_counter()
    got = run_query(db)
    ms = (time.perf_counter() - start) * 1000
    check_rows(got, COLUMNS, expected(rows))
    metric("time", ms, "ms")
    check(ms < 10_000, "too slow: this should take about a second")
