import numpy as np
from harness import best_ms, check, check_array, check_eq, metric, perf, sample, test
from solution import volume_by_price


def slow(price, size):
    totals = {}
    for p, q in zip(price, size):
        totals[p] = totals.get(p, 0) + q
    return dict(sorted(totals.items()))


def same(price, size):
    p, q = np.array(price, dtype=np.int64), np.array(size, dtype=np.int64)
    p0, q0 = p.copy(), q.copy()
    prices, volumes = volume_by_price(p, q)
    expected = slow(p0.tolist(), q0.tolist())
    check_eq([str(prices.dtype), str(volumes.dtype)], ["int64", "int64"], "the dtypes")
    check_eq(prices.tolist(), list(expected), "prices")
    check_eq(volumes.tolist(), list(expected.values()), "volumes")
    check_array(p, p0, what="price, which you mustn't change,")
    check_array(q, q0, what="size, which you mustn't change,")


@sample("the example")
def _():
    same([101, 100, 101], [5, 7, 1])


@test("no trades, and one trade")
def _():
    same([], [])
    same([3], [4])


@test("negative prices, and prices far apart")
def _():
    same([-3, 10**15, 5, -3, 5], [1, 2, 3, 4, 5])


@test("large totals are exact")
def _():
    same([7, 7, 7, 8], [2**61, 2**61 - 5, 3, 2**53 + 1])


@test("random trades match a dictionary")
def _():
    rng = np.random.default_rng(1)
    for _ in range(200):
        n = int(rng.integers(1, 80))
        same(rng.integers(-5, 6, n), rng.integers(1, 1000, n))


@perf("1,000,000 trades at 200 prices")
def _():
    rng = np.random.default_rng(2)
    p, q = rng.integers(10_000, 10_200, 1_000_000), rng.integers(1, 1000, 1_000_000)
    ms, slow_ms = best_ms(lambda: volume_by_price(p, q)), best_ms(lambda: slow(p, q))
    metric("yours", ms, "ms")
    metric("a Python loop over the arrays", slow_ms, "ms")
    check(ms < slow_ms, "too slow: it must be faster than the loop")
