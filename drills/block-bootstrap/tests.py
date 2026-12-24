import math

import numpy as np
from harness import check, check_array, check_close, sample, test
from solution import sharpe_interval


def slow(returns, starts, block, level):
    n, sharpes = len(returns), []
    for row in starts.tolist():
        days = [(s + k) % n for s in row for k in range(block)][:n]
        x = [float(returns[d]) for d in days]
        mean = math.fsum(x) / n
        sd = math.sqrt(math.fsum((v - mean) ** 2 for v in x) / (n - 1))
        sharpes.append(mean / sd * math.sqrt(252))
    return [float(np.quantile(sharpes, q)) for q in ((1 - level) / 2, (1 + level) / 2)]


def compare(returns, starts, block, level, expected=None, tolerance=1e-8):
    before = returns.copy(), starts.copy()
    got = sharpe_interval(returns, starts, block, level)
    check_array(returns, before[0], what="returns, which you mustn't change,")
    check_array(starts, before[1], what="starts, which you mustn't change,")
    check(isinstance(got, tuple) and len(got) == 2, "expected a tuple of two floats")
    check(all(type(v) is float for v in got), f"expected plain Python floats, got {[type(v).__name__ for v in got]}")
    for name, a, e in zip(("low", "high"), got, expected or slow(returns, starts, block, level)):
        check_close(a, e, tolerance, what=f"{name} (n = {len(returns)}, block = {block}, level = {level})")


def draw(rng, n, block, resamples):
    return rng.integers(0, n, (resamples, -(-n // block)))


EXAMPLE = np.array([0.01, 0.02, -0.01, 0.03, 0.00])


@sample("the example")
def _():
    compare(EXAMPLE, np.array([[0, 1, 2], [3, 0, 4], [2, 2, 2]]), 2, 0.5, (5.31391, 10.44532), 1e-5)


@sample("a block carries on from the first day after the last")
def _():
    compare(EXAMPLE, np.array([[3, 1]]), 4, 0.9)


@test("blocks of one day, and one block of every day")
def _():
    compare(EXAMPLE, np.array([[0, 1, 2, 3, 4], [4, 4, 1, 0, 2]]), 1, 0.8)
    compare(EXAMPLE, np.array([[0], [2], [4]]), 5, 0.95)
    compare(np.array([0.01, -0.02]), np.array([[1, 0], [0, 1]]), 1, 0.5)


@test("random returns match one resample at a time")
def _():
    rng = np.random.default_rng(4)
    for _ in range(60):
        n = int(rng.integers(8, 60))
        block = int(rng.integers(1, n + 1))
        x = rng.normal(0.0005, 0.01, n)
        compare(x, draw(rng, n, block, int(rng.integers(1, 40))), block, float(rng.uniform(0.05, 0.99)))


@test("ten years of days, resampled 1,000 times")
def _():
    rng = np.random.default_rng(5)
    x = rng.normal(0.0004, 0.01, 2520)
    compare(x, draw(rng, 2520, 21, 1000), 21, 0.95)
