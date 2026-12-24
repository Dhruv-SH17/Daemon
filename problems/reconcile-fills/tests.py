import numpy as np
import pandas as pd
from harness import best_ms, check, check_frame, metric, perf, sample, test
from solution import reconcile

TYPES = {"exec_id": "str", "symbol": "str", "side": "int64", "price": "float64", "size": "int64"}
OUT = {"exec_id": "str", "occurrence": "int64", "status": "str", "fields": "str", "cash": "float64"}


def fills(rows): return pd.DataFrame(rows, columns=list(TYPES)).astype(TYPES)
def result(rows): return pd.DataFrame(rows, columns=list(OUT)).astype(OUT)


def slow(ours, broker, tolerance):
    tables = []
    for t in (ours, broker):
        rows, seen = {}, {}
        for r in t.itertuples(index=False):
            k = seen[r.exec_id] = seen.get(r.exec_id, -1) + 1
            rows[r.exec_id, k] = r
        tables.append(rows)
    out = []
    for key in sorted(set(tables[0]) | set(tables[1])):
        a, b = tables[0].get(key), tables[1].get(key)
        cash = [-x.side * x.price * x.size if x else 0.0 for x in (a, b)]
        fields = [f for f in ("symbol", "side", "price", "size")
                  if (abs(a.price - b.price) > tolerance if f == "price" else getattr(a, f) != getattr(b, f))] if a and b else []
        if not a or not b or fields:
            out.append((*key, "extra" if not a else "missing" if not b else "mismatch", ",".join(fields), cash[1] - cash[0]))
    return result(out)


@sample("the example")
def _():
    ours = fills([("E1", "ABC", 1, 10, 100), ("E2", "ABC", -1, 10.5, 100), ("E3", "XYZ", 1, 20, 50)])
    broker = fills([("E1", "ABC", 1, 10, 100), ("E2", "ABC", -1, 10.4, 80), ("E2", "ABC", -1, 10.5, 100)])
    check_frame(reconcile(ours, broker, 0.001), result([("E2", 0, "mismatch", "price,size", -218.0), ("E2", 1, "extra", "", 1050.0), ("E3", 0, "missing", "", 1000.0)]))


@sample("small differences in price are allowed")
def _():
    ours = fills([("E1", "ABC", 1, 10.0, 100), ("E2", "ABC", 1, 10.0, 100)])
    broker = fills([("E2", "ABC", 1, 10.02, 100), ("E1", "ABC", 1, 10.004, 100)])
    check_frame(reconcile(ours, broker, 0.01), result([("E2", 0, "mismatch", "price", -2.0)]))


@test("every field can differ")
def _():
    ours, broker = fills([("E1", "ABC", 1, 10, 100)]), fills([("E1", "XYZ", -1, 20, 50)])
    check_frame(reconcile(ours, broker, 0.01), result([("E1", 0, "mismatch", "symbol,side,price,size", 2000.0)]))


@test("ids repeated in both tables are paired in order")
def _():
    a, b = ("E1", "ABC", 1, 10, 100), ("E1", "ABC", 1, 11, 100)
    check_frame(reconcile(fills([a, b]), fills([a, b]), 0.01), result([]))
    check_frame(reconcile(fills([a, b, b]), fills([b, b]), 0.01), result([("E1", 0, "mismatch", "price", -100.0), ("E1", 2, "missing", "", 1100.0)]))


@test("empty tables")
def _():
    one = fills([("E1", "ABC", 1, 10, 100)])
    check_frame(reconcile(fills([]), fills([]), 0.01), result([]))
    check_frame(reconcile(one, one, 0.01), result([]))
    check_frame(reconcile(one, fills([]), 0.01), result([("E1", 0, "missing", "", 1000.0)]))
    check_frame(reconcile(fills([]), one, 0.01), result([("E1", 0, "extra", "", -1000.0)]))


def invent(rng, n, ids):
    """The same fills twice, with mistakes in the second table."""
    base = pd.DataFrame({"exec_id": [f"E{i}" for i in rng.integers(0, ids, n)], "symbol": rng.choice(["ABC", "XYZ"], n), "side": rng.choice([-1, 1], n),
                         "price": np.round(rng.uniform(9, 11, n), 2), "size": rng.integers(1, 9, n) * 100}).astype(TYPES)
    other = base.copy()
    other["price"] += rng.choice([0, 0.001, 0.05], n, p=[0.8, 0.1, 0.1])
    other["size"] += rng.choice([0, 100], n, p=[0.9, 0.1])
    other["side"] *= rng.choice([1, -1], n, p=[0.95, 0.05])
    keep_a, keep_b = rng.random(n) < 0.9, rng.random(n) < 0.9
    return base[keep_a], other[keep_b].sample(frac=1, random_state=int(rng.integers(1 << 30)))


@test("random tables match a dictionary, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        n = int(rng.integers(1, 60))
        a, b = invent(rng, n, 2 * n if i % 2 else n // 2 + 1)
        a.index = rng.integers(0, 9, len(a))
        a0, b0 = a.copy(deep=True), b.copy(deep=True)
        check_frame(reconcile(a, b, 0.01), slow(a, b, 0.01), tolerance=1e-6, what=f"case {i}")
        check_frame(a, a0, what="ours, which you mustn't change,")
        check_frame(b, b0, what="broker, which you mustn't change,")


@perf("200,000 fills")
def _():
    a, b = invent(np.random.default_rng(2), 200_000, 2_000_000)
    ms = best_ms(lambda: reconcile(a, b, 0.01), 1)
    metric("time", ms, "ms")
    check(ms < 15_000, "too slow: this should take a second or two")
