import numpy as np
from harness import check, check_close, sample, test
from solution import RollingRegression


def line(x, y):
    dx, dy = x - x.mean(), y - y.mean()
    slope = (dx @ dy) / (dx @ dx)
    return slope, y.mean() - slope * x.mean()


def compare(x, y, window, every=1, tolerance=1e-6):
    r = RollingRegression(window)
    for i, (a, b) in enumerate(zip(x.tolist(), y.tolist())):
        got = r.update(a, b)
        if i == 0:
            check(len(got) == 2 and all(v != v for v in got), f"after one point | expected (nan, nan), got {got}")
        elif i % every == 0 or i == len(x) - 1:
            at = slice(max(0, i - window + 1), i + 1)
            slope, intercept = line(x[at], y[at])
            check_close(got[0], slope, tolerance, what=f"slope after update {i} (window = {window})")
            check(abs(got[1] + got[0] * a - (intercept + slope * a)) <= tolerance,
                  f"the line's value at the latest x, after update {i} (window = {window}) | expected {intercept + slope * a}, got {got[1] + got[0] * a}")


@sample("the example")
def _():
    r = RollingRegression(3)
    r.update(1.0, 2.0)
    for point, expected in (((2.0, 4.0), (2.0, 0.0)), ((3.0, 9.0), (3.5, -2.0)), ((4.0, 5.0), (0.5, 4.5))):
        got = r.update(*point)
        check_close(got[0], expected[0], what=f"slope after {point}")
        check_close(got[1], expected[1], what=f"intercept after {point}")


@sample("one point has no line")
def _():
    got = RollingRegression(2).update(5.0, 7.0)
    check(len(got) == 2 and all(v != v for v in got), f"expected (nan, nan), got {got}")


@test("small windows of random points")
def _():
    rng = np.random.default_rng(8)
    for window in (2, 3, 5, 17, 500):
        x = rng.normal(0, 1, 300) + np.arange(300) % 7
        compare(x, 0.7 * x + rng.normal(0, 1, 300), window)


@test("two instruments don't share their state")
def _():
    a, b = RollingRegression(3), RollingRegression(3)
    a.update(1.0, 1.0)
    b.update(1.0, 5.0)
    check_close(a.update(2.0, 3.0)[0], 2.0, what="slope of the first")
    check_close(b.update(2.0, 4.0)[0], -1.0, what="slope of the second")


@test("prices around 50,000")
def _():
    rng = np.random.default_rng(9)
    x = 50_000 + rng.normal(0, 1, 20_000).cumsum()
    y = 1.3 * x - 15_000 + rng.normal(0, 1, 20_000)
    compare(x, y, 20, every=7)
    compare(x, y, 1000, every=97)


@test("200,000 updates with a window of 100,000")
def _():
    rng = np.random.default_rng(10)
    x = 50_000 + rng.normal(0, 1, 200_000)
    y = 0.8 * x + 10_000 + rng.normal(0, 1, 200_000)
    compare(x, y, 100_000, every=40_000)
