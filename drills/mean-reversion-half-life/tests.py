import math

import numpy as np
from harness import check_array, check_close, sample, test
from solution import fit_ar1


def same(got, want, what="", tolerance=1e-6):
    for name, a, b in zip(("phi", "mean", "half_life"), got, want, strict=True):
        check_close(a, b, tolerance, f"{what} {name}".strip())


def ar1(rng, n, phi, mean, noise=1.0):
    x = [mean]
    for e in rng.normal(0, noise, n - 1):
        x.append(mean + phi * (x[-1] - mean) + e)
    return np.array(x)


@sample("the example")
def _():
    same(fit_ar1(np.array([18.0, 14.0, 12.0, 11.0])), (0.5, 10, 1))


@sample("a slow spread that starts below its mean")
def _():
    x = 3 - 2 * 0.9 ** np.arange(20.0)
    same(fit_ar1(x), (0.9, 3, 6.578813479))


@test("a series that runs away has no mean and never comes back")
def _():
    same(fit_ar1(1.1 ** np.arange(10.0)), (1.1, math.nan, math.inf))


@test("a series that jumps past its mean")
def _():
    same(fit_ar1(5 + 8 * (-0.5) ** np.arange(8.0)), (-0.5, 5, 0))


@test("too little to fit")
def _():
    nan = math.nan
    for x in ([], [1.0], [1.0, 2.0], [4.0, 4.0, 4.0], [4.0, 4.0, 4.0, 5.0], [0.1] * 9):
        same(fit_ar1(np.array(x, dtype="float64")), (nan, nan, nan), f"x = {x},")


@test("a small spread on a large level")
def _():
    same(fit_ar1(1e6 + 0.5 * 0.8 ** np.arange(12.0)), (0.8, 1e6, 3.106283720))


@test("random series match a separate fit, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        phi = float(rng.uniform(0.3, 0.97))
        x = ar1(rng, int(rng.integers(50, 400)), phi, float(rng.uniform(-50, 50)))
        before = x.copy()
        slope, c = np.linalg.lstsq(np.column_stack([x[:-1], np.ones(len(x) - 1)]), x[1:], rcond=None)[0]
        want = (slope, c / (1 - slope), math.log(0.5) / math.log(slope) if slope > 0 else 0)
        same(fit_ar1(x), want, f"case {i},")
        check_array(x, before, what="x, which you mustn't change,")
