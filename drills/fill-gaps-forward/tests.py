import numpy as np
from harness import best_ms, check, check_array, metric, perf, sample, test
from solution import fill_forward

NAN = np.nan


def slow(x, limit):
    out, last, at = [], NAN, 0
    for i, v in enumerate(x):
        if v == v:
            last, at = v, i
        out.append(last if i - at <= limit else NAN)
    return out


def same(x, limit):
    x = np.array(x, dtype=float)
    before = x.copy()
    got = fill_forward(x, limit)
    check_array(got, np.array(slow(before.tolist(), limit), dtype=float), what=f"the result with limit = {limit}")
    check_array(x, before, what="x, which you mustn't change,")
    check(got.dtype == np.float64, f"expected float64, got {got.dtype}")
    check(not np.shares_memory(got, x), "the result must be a new array")


@sample("the example")
def _():
    check_array(fill_forward(np.array([NAN, 5.0, NAN, NAN, NAN, 7.0]), 2), [NAN, 5, 5, 5, NAN, 7])


@test("empty, nothing missing, all missing, and a limit of 0")
def _():
    for x in ([], [1, 2, 3], [NAN] * 4, [NAN], [4, NAN, NAN]):
        for limit in (0, 1, 100):
            same(x, limit)


@test("random gaps match a loop")
def _():
    rng = np.random.default_rng(1)
    for _ in range(300):
        x = rng.normal(0, 1, rng.integers(1, 40))
        x[rng.random(len(x)) < rng.choice([0.1, 0.5, 0.9])] = NAN
        same(x, int(rng.integers(0, 12)))


@perf("1,000,000 values")
def _():
    rng = np.random.default_rng(2)
    x = rng.normal(0, 1, 1_000_000)
    x[rng.random(len(x)) < 0.5] = NAN
    values = x.tolist()
    ms, slow_ms = best_ms(lambda: fill_forward(x, 5)), best_ms(lambda: slow(values, 5))
    metric("yours", ms, "ms")
    metric("a Python loop", slow_ms, "ms")
    check(ms < slow_ms, "too slow: it must be faster than the loop")
