import numpy as np
from harness import check, check_array, sample, test
from solution import passive_fills


def ints(values):
    return np.array(values, dtype="int64")


def slow(price, quantity, ahead, prices, sizes):
    out = []
    for p, size in zip(prices.tolist(), sizes.tolist()):
        fill = 0
        if p < price:
            fill = quantity
        elif p == price:
            used = min(ahead, size)
            ahead -= used
            fill = min(quantity, size - used)
        quantity -= fill
        out.append(fill)
    return out


def same(price, quantity, ahead, prices, sizes, want):
    got = passive_fills(price, quantity, ahead, ints(prices), ints(sizes))
    check_array(got, ints(want))
    check(got.dtype == np.int64, f"expected dtype int64, got {got.dtype}")


@sample("the example")
def _():
    same(100, 50, 200, [101, 100, 100, 101, 100, 99], [80, 150, 70, 10, 10, 5], [0, 0, 20, 0, 10, 20])


@sample("a touch isn't a fill")
def _():
    same(100, 10, 500, [100, 101], [300, 40], [0, 0])


@test("an empty queue, and a trade larger than the order")
def _():
    same(100, 10, 0, [100, 100], [25, 25], [10, 0])


@test("the queue ends exactly at the end of a trade")
def _():
    same(100, 10, 30, [100, 100], [30, 4], [0, 4])


@test("a trade through the price fills everything, whatever its size")
def _():
    same(100, 500, 9000, [101, 98, 100, 97], [1, 1, 600, 1], [0, 500, 0, 0])


@test("no trades")
def _():
    same(100, 10, 5, [], [], [])


@test("random orders match one trade at a time, and the inputs aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(300):
        n = int(rng.integers(1, 40))
        prices, sizes = 100 + rng.choice([-1, 0, 1], n, p=[0.04, 0.48, 0.48]), rng.integers(1, 50, n)
        quantity, ahead = int(rng.integers(1, 120)), int(rng.integers(0, 300))
        before = prices.copy(), sizes.copy()
        check_array(passive_fills(100, quantity, ahead, prices, sizes), ints(slow(100, quantity, ahead, prices, sizes)), what=f"case {i}")
        check_array(prices, before[0], what="trade_prices, which you mustn't change,")
        check_array(sizes, before[1], what="trade_sizes, which you mustn't change,")
