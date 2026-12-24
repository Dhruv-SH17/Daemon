import math
import statistics

import numpy as np
from harness import check, check_array, check_close, check_raises, sample, test
from solution import mean_test

NAN = np.nan


def compare(values, p=None):
    x = np.array(values, dtype=np.float64)
    before = x.copy()
    got = mean_test(x)
    check_array(x, before, what="profits, which you mustn't change,")
    check(isinstance(got, tuple) and len(got) == 4, "expected a tuple of four floats")
    check(all(type(v) is float for v in got), f"expected plain Python floats, got {[type(v).__name__ for v in got]}")
    present = [float(v) for v in x if v == v]
    mean = statistics.fmean(present)
    error = statistics.stdev(present) / math.sqrt(len(present))
    check_close(got[0], mean, what="mean")
    check_close(got[1], error, what="standard error")
    check_close(got[2], mean / error, 1e-8, what="t-statistic")
    expected = math.erfc(abs(mean / error) / math.sqrt(2)) if p is None else p
    check_close(got[3] / expected, 1.0, 1e-6, what=f"p-value, as a multiple of the right one ({expected:.7g}),")


@sample("the example")
def _():
    got = mean_test(np.array([3.0, -1.0, NAN, 2.0, 0.0]))
    for name, a, e in zip(("mean", "standard error", "t-statistic", "p-value"), got, (1.0, 0.9128709, 1.0954451, 0.2733217)):
        check_close(a, e, 1e-6, what=name)


@sample("a loss is as surprising as a profit")
def _():
    compare([-3.0, 1.0, -2.0, 0.0], 0.27332168)


@test("two values, and too few")
def _():
    compare([1.0, 2.0])
    compare([NAN, 5.0, NAN, -4.0])
    for bad in ([], [1.0], [NAN, NAN], [NAN, 3.0, NAN]):
        check_raises(ValueError, mean_test, np.array(bad, dtype=np.float64))


@test("an average of exactly zero has a p-value of 1")
def _():
    compare([1.0, -1.0, 2.0, -2.0], 1.0)


@test("tiny p-values keep their precision")
def _():
    for centre in (0.6, 1.0, 1.5, 2.0):
        compare([centre + 1, centre - 1] * 100)
        compare([-centre + 1, -centre - 1] * 100)


@test("random samples with missing days")
def _():
    rng = np.random.default_rng(3)
    for _ in range(200):
        x = rng.normal(rng.uniform(-1, 1), rng.uniform(0.1, 20), int(rng.integers(5, 300)))
        x[rng.random(len(x)) < 0.2] = NAN
        if np.count_nonzero(~np.isnan(x)) >= 2:
            compare(x)
