import numpy as np
from harness import check, check_array, sample, test
from solution import newey_west


def slow(X, y, lags):
    """The double sum over pairs of times."""
    n, k = X.shape
    bread = np.linalg.inv(X.T @ X)
    coef = bread @ X.T @ y
    e = y - X @ coef
    S = np.zeros((k, k))
    for t in range(n):
        for s in range(max(0, t - lags), min(n, t + lags + 1)):
            S += (1 - abs(t - s) / (lags + 1)) * e[t] * e[s] * np.outer(X[t], X[s])
    return coef, np.sqrt(np.diag(bread @ S @ bread))


def compare(X, y, lags, expected=None):
    before = X.copy(), y.copy()
    got = newey_west(X, y, lags)
    check_array(X, before[0], what="X, which you mustn't change,")
    check_array(y, before[1], what="y, which you mustn't change,")
    check(isinstance(got, tuple) and len(got) == 2, "expected a tuple of two arrays")
    for name, a, e in zip(("coefficients", "standard errors"), got, expected or slow(X, y, lags)):
        check_array(a, e, 1e-7, what=f"{name} (n = {len(y)}, lags = {lags})")


ONES, HILL = np.ones((6, 1)), np.array([1.0, 2.0, 3.0, 3.0, 2.0, 1.0])


@sample("the example without lags")
def _():
    compare(ONES, HILL, 0, ([2.0], [1 / 3]))


@sample("the example with one lag")
def _():
    compare(ONES, HILL, 1, ([2.0], [5**0.5 / 6]))


@test("changing volatility, without lags")
def _():
    rng = np.random.default_rng(11)
    x = rng.normal(0, 1, 150)
    compare(np.column_stack([np.ones(150), x]), 0.5 * x + np.abs(x) * rng.normal(0, 1, 150), 0)


@test("a column with no intercept")
def _():
    rng = np.random.default_rng(12)
    x = rng.normal(1, 1, 80)
    compare(x[:, None], 3 + x + rng.normal(0, 1, 80), 4)


@test("as many lags as there can be")
def _():
    compare(np.column_stack([np.ones(5), [1.0, 0.0, 2.0, 5.0, 3.0]]), np.array([1.0, 4.0, 2.0, 2.0, 7.0]), 4)


@test("random regressions match the double sum")
def _():
    rng = np.random.default_rng(13)
    for _ in range(25):
        n, k = int(rng.integers(12, 70)), int(rng.integers(1, 5))
        X = rng.normal(0, 1, (n, k)).cumsum(axis=0) * 0.3 + rng.normal(0, 1, (n, k))
        compare(X, X.sum(axis=1) + rng.normal(0, 1, n).cumsum(), int(rng.integers(0, 10)))
