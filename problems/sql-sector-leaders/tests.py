import random
import sqlite3
from harness import check_rows, run_query, sample, test

COLUMNS = ["day", "sector", "place", "symbol", "ret"]


def database(symbols, closes):
    db = sqlite3.connect(":memory:")
    db.executescript("""CREATE TABLE symbols (symbol TEXT PRIMARY KEY, sector TEXT);
        CREATE TABLE closes (symbol TEXT NOT NULL, day TEXT NOT NULL, close REAL NOT NULL, PRIMARY KEY (symbol, day));""")
    db.executemany("INSERT INTO symbols VALUES (?, ?)", symbols)
    db.executemany("INSERT INTO closes VALUES (?, ?, ?)", closes)
    return db


def expected(symbols, closes):
    sectors, last, groups = dict(symbols), {}, {}
    for symbol, day, close in sorted(closes, key=lambda r: r[1]):
        if symbol in last:
            groups.setdefault((day, sectors.get(symbol) or "Unknown"), []).append((close / last[symbol] - 1, symbol))
        last[symbol] = close
    out = []
    for (day, sector), rows in groups.items():
        for ret, symbol in rows:
            place = 1 + sum(r > ret for r, _ in rows)
            if place <= 2:
                out.append((day, sector, place, symbol, ret))
    return sorted(out)


@sample("the example")
def _():
    closes = [("AAA", "2026-01-05", 10), ("BBB", "2026-01-05", 20), ("CCC", "2026-01-05", 30), ("AAA", "2026-01-06", 11), ("BBB", "2026-01-06", 22), ("CCC", "2026-01-06", 30)]
    db = database([("AAA", "Tech"), ("BBB", "Tech"), ("CCC", "Tech")], closes)
    check_rows(run_query(db), COLUMNS, [("2026-01-06", "Tech", 1, "AAA", 0.1), ("2026-01-06", "Tech", 1, "BBB", 0.1)])


@sample("a weekend, and a tie for second")
def _():
    symbols = [(s, "Tech") for s in "ABCD"]
    closes = [(s, "2026-01-02", 10) for s in "ABCD"] + [("A", "2026-01-05", 12), ("B", "2026-01-05", 11), ("C", "2026-01-05", 11), ("D", "2026-01-05", 9)]
    check_rows(run_query(database(symbols, closes)), COLUMNS, [("2026-01-05", "Tech", 1, "A", 0.2), ("2026-01-05", "Tech", 2, "B", 0.1), ("2026-01-05", "Tech", 2, "C", 0.1)])


@test("symbols with no sector")
def _():
    symbols = [("A", None), ("B", "Tech")]
    closes = [(s, f"2026-01-0{d}", 10 * d) for s in "ABC" for d in (5, 6)]
    check_rows(run_query(database(symbols, closes)), COLUMNS, expected(symbols, closes))


@test("a symbol's first day isn't ranked")
def _():
    symbols = [("A", "Tech"), ("B", "Tech"), ("C", "Tech")]
    closes = [("A", "2026-01-05", 10), ("A", "2026-01-06", 9), ("B", "2026-01-06", 10), ("C", "2026-01-06", 10)]
    check_rows(run_query(database(symbols, closes)), COLUMNS, [("2026-01-06", "Tech", 1, "A", -0.1)])


@test("no closes")
def _():
    check_rows(run_query(database([("A", "Tech")], [])), COLUMNS, [])


@test("random closes, with gaps and ties")
def _():
    rng = random.Random(2)
    for i in range(40):
        names = [f"S{k}" for k in range(rng.randint(1, 10))]
        symbols = [(s, rng.choice(["Tech", "Oil", None])) for s in names if rng.random() < 0.9]
        closes = [(s, f"2026-01-{d:02}", float(rng.choice([8, 10, 12, 20]))) for s in names for d in range(5, 12) if rng.random() < 0.7]
        rng.shuffle(closes)
        check_rows(run_query(database(symbols, closes)), COLUMNS, expected(symbols, closes), what=f"case {i}")
