import numpy as np
from harness import check, check_array, check_close, sample, test
from solution import least_squares


def fit(X, y):
    before = X.copy(), y.copy()
    got = least_squares(X, y)
    check_array(X, before[0], what="X, which you mustn't change,")
    check_array(y, before[1], what="y, which you mustn't change,")
    check(type(got.r_squared) is float, f"r_squared must be a plain Python float, got {type(got.r_squared).__name__}")
    return got


def reference(X, y):
    """The normal equations, which are accurate enough for well-behaved columns."""
    n, k = X.shape
    A = np.column_stack([np.ones(n), X])
    inverse = np.linalg.inv(A.T @ A)
    coef = inverse @ A.T @ y
    e = y - A @ coef
    covariance = inverse * (e @ e) / (n - k - 1)
    return coef, covariance, 1 - e @ e / ((y - y.mean()) ** 2).sum()


def compare(X, y):
    got = fit(X, y)
    coef, covariance, r_squared = reference(X, y)
    error = np.sqrt(np.diag(covariance))
    check_array(got.coef, coef, 1e-7, what="coef")
    check_array(got.std_error, error, 1e-7, what="std_error")
    check_array(got.t_stat, coef / error, 1e-6, what="t_stat")
    check_close(got.r_squared, r_squared, 1e-8, what="r_squared")


@sample("the example")
def _():
    got = fit(np.array([[-2.0], [-1.0], [0.0], [1.0], [2.0]]), np.array([-3.0, -1.0, 1.0, 1.0, 4.0]))
    check_array(got.coef, [0.4, 1.6], 1e-6, what="coef")
    check_array(got.std_error, [0.3265986, 0.2309401], 1e-6, what="std_error")
    check_array(got.t_stat, [1.2247449, 6.9282032], 1e-6, what="t_stat")
    check_close(got.r_squared, 0.9411765, 1e-6, what="r_squared")


@sample("a large average in y doesn't raise R-squared")
def _():
    X = np.array([[-2.0], [-1.0], [0.0], [1.0], [2.0]])
    got = fit(X, np.array([-3.0, -1.0, 1.0, 1.0, 4.0]) + 1000)
    check_close(got.r_squared, 0.9411765, 1e-6, what="r_squared")
    check_close(got.coef[0], 1000.4, 1e-6, what="the intercept")


@test("the fewest rows allowed")
def _():
    compare(np.array([[1.0], [2.0], [4.0]]), np.array([1.0, 3.0, 2.0]))
    compare(np.array([[1.0, 0.0], [2.0, 1.0], [4.0, 0.0], [3.0, 5.0]]), np.array([1.0, 3.0, 2.0, 7.0]))


@test("random regressions with several columns")
def _():
    rng = np.random.default_rng(6)
    for _ in range(100):
        k = int(rng.integers(1, 7))
        n = int(rng.integers(k + 5, 200))
        X = rng.normal(rng.uniform(-2, 2, k), 1.0, (n, k))
        compare(X, 0.5 + X @ rng.normal(0, 1, k) + rng.normal(0, 2, n))


@test("two columns that are nearly the same")
def _():
    rng = np.random.default_rng(7)
    n, tiny = 500, 2.0**-23
    a = rng.normal(0, 1, n)
    b = a + tiny * rng.normal(0, 1, n)
    y = 1 + a + b + rng.normal(0, 1, n)
    got = fit(np.column_stack([a, b]), y)

    # b - a is exact in doubles. Regressing on a and the scaled difference is well behaved,
    # and a change of variables turns that fit into the one that we want.
    coef, covariance, r_squared = reference(np.column_stack([a, (b - a) / tiny]), y)
    change = np.array([[1, 0, 0], [0, 1, -1 / tiny], [0, 0, 1 / tiny]])
    coef, error = change @ coef, np.sqrt(np.diag(change @ covariance @ change.T))
    check_array(got.coef / coef, np.ones(3), 1e-5, what="coef, as a multiple of the right one,")
    check_array(got.std_error / error, np.ones(3), 1e-5, what="std_error, as a multiple of the right one,")
    check_array(got.t_stat / (coef / error), np.ones(3), 1e-5, what="t_stat, as a multiple of the right one,")
    check_close(got.r_squared, r_squared, 1e-5, what="r_squared")
