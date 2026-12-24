import numpy as np
import pandas as pd
from harness import best_ms, check, check_eq, check_frame, metric, perf, sample, test
from solution import classify

DAY = pd.Timestamp("2026-01-05 09:30:00").as_unit("ns").value


def table(rows, columns):
    """The times are in seconds after 09:30."""
    df = pd.DataFrame(rows, columns=["time", "symbol", *columns])
    df = df.astype({"symbol": "str", **{c: "int64" for c in ["time", *columns]}})
    df["time"] = pd.to_datetime(DAY + df["time"] * 10**9, unit="ns")
    return df


def trades(rows): return table(rows, ["price", "size"])
def quotes(rows): return table(rows, ["bid", "ask"])


def slow(t, q):
    bids, asks, sides = [], [], []
    ts, qs = list(t.itertuples(index=False)), list(q.itertuples(index=False))
    for i, x in enumerate(ts):
        best = None
        for y in qs:
            if y.symbol == x.symbol and y.time < x.time and (best is None or y.time >= best.time):
                best = y
        side = 0 if best is None else int(np.sign(2 * x.price - best.bid - best.ask))
        if side == 0:
            earlier = [(y.time, j, y.price) for j, y in enumerate(ts) if y.symbol == x.symbol and (y.time, j) < (x.time, i) and y.price != x.price]
            side = int(np.sign(x.price - max(earlier)[2])) if earlier else 0
        bids.append(np.nan if best is None else best.bid), asks.append(np.nan if best is None else best.ask), sides.append(side)
    return t.assign(bid=np.array(bids, float), ask=np.array(asks, float), side=np.array(sides, np.int8))


def sides(t, q):
    return classify(trades(t), quotes(q))["side"].tolist()


@sample("the example")
def _():
    t = trades([(1, "ABC", 104, 5), (2, "ABC", 102, 5), (3, "ABC", 102, 5)])
    got = classify(t, quotes([(0, "ABC", 100, 104), (2, "ABC", 101, 105)]))
    check_frame(got, t.assign(bid=[100.0, 100.0, 101.0], ask=[104.0, 104.0, 105.0], side=np.array([1, -1, -1], np.int8)))


@sample("trades come back in their own order, with their own index")
def _():
    t = trades([(3, "ABC", 100, 1), (1, "XYZ", 50, 2), (2, "ABC", 104, 3)])
    t.index = [7, 7, 2]
    got = classify(t, quotes([(0, "ABC", 100, 104), (0, "XYZ", 50, 52)]))
    check_frame(got, t.assign(bid=[100.0, 50.0, 100.0], ask=[104.0, 52.0, 104.0], side=np.array([-1, -1, 1], np.int8)))


@test("without quotes, only the tick test is left")
def _():
    check_eq(sides([(1, "A", 10, 1), (2, "A", 10, 1), (3, "A", 11, 1), (4, "A", 11, 1), (5, "A", 9, 1), (6, "A", 9, 1)], []), [0, 0, 1, 1, -1, -1], "side")


@test("the tick test keeps symbols apart")
def _():
    check_eq(sides([(1, "A", 10, 1), (2, "B", 20, 1), (3, "A", 10, 1), (4, "B", 19, 1), (5, "A", 12, 1)], []), [0, 0, 0, -1, 1], "side")


@test("the last of several quotes with the same time counts")
def _():
    check_eq(sides([(5, "A", 102, 1)], [(1, "A", 100, 102), (1, "A", 102, 106), (0, "A", 90, 91)]), [-1], "side")


@test("midpoints between two ticks")
def _():
    check_eq(sides([(5, "A", 100, 1), (6, "A", 101, 1)], [(1, "A", 100, 101)]), [-1, 1], "side")


@test("trades at the same time are in row order")
def _():
    check_eq(sides([(2, "A", 11, 1), (2, "A", 12, 1), (1, "A", 13, 1), (2, "A", 12, 1)], []), [-1, 1, 0, 1], "side")


@test("empty tables")
def _():
    none, one = trades([]), trades([(1, "A", 10, 1)])
    empty = {"bid": np.array([], float), "ask": np.array([], float), "side": np.array([], np.int8)}
    check_frame(classify(none, quotes([])), none.assign(**empty))
    check_frame(classify(none, quotes([(1, "A", 1, 2)])), none.assign(**empty))
    check_frame(classify(one, quotes([])), slow(one, quotes([])))


@test("random tables match a full search, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        n, m = rng.integers(1, 40, 2)
        t = trades({"time": rng.integers(0, 25, n), "symbol": rng.choice(["A", "B", "C"], n), "price": rng.integers(98, 104, n), "size": rng.integers(1, 9, n)})
        bid = rng.integers(97, 102, m)
        q = quotes({"time": rng.integers(0, 25, m), "symbol": rng.choice(["A", "B", "D"], m), "bid": bid, "ask": bid + rng.integers(1, 5, m)})
        t.index, q.index = rng.integers(0, 9, n), rng.integers(0, 9, m)
        t0, q0 = t.copy(deep=True), q.copy(deep=True)
        check_frame(classify(t, q), slow(t, q), what=f"case {i}")
        check_frame(t, t0, what="trades, which you mustn't change,")
        check_frame(q, q0, what="quotes, which you mustn't change,")


@perf("a million trades and a million quotes")
def _():
    rng, n = np.random.default_rng(2), 1_000_000
    names = np.array([f"S{i}" for i in range(100)])
    t = trades({"time": rng.integers(0, 20_000, n), "symbol": rng.choice(names, n), "price": rng.integers(98, 104, n), "size": np.ones(n, int)})
    bid = rng.integers(97, 102, n)
    q = quotes({"time": rng.integers(0, 20_000, n), "symbol": rng.choice(names, n), "bid": bid, "ask": bid + 2})
    ms = best_ms(lambda: classify(t, q), 1)
    metric("time", ms, "ms")
    check(ms < 15_000, "too slow: this should take about a second")
