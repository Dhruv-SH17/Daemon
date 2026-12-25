import numpy as np
from harness import check, check_array, check_raises, sample, test
from solution import cholesky


@sample("the example")
def _():
    check_array(cholesky(np.array([[4.0, 2.0], [2.0, 5.0]])), [[2, 0], [1, 2]])


@sample("one asset")
def _():
    check_array(cholesky(np.array([[9.0]])), [[3.0]])


@test("three assets")
def _():
    a = np.array([[1.0, 0.5, 0.3], [0.5, 1.0, 0.4], [0.3, 0.4, 1.0]])
    check_array(cholesky(a), np.linalg.cholesky(a))


@test("correlations that contradict each other")
def _():
    check_raises(ValueError, cholesky, np.array([[1.0, 0.9, -0.9], [0.9, 1.0, 0.9], [-0.9, 0.9, 1.0]]))


@test("two identical assets")
def _():
    check_raises(ValueError, cholesky, np.array([[1.0, 1.0], [1.0, 1.0]]))


@test("random matrices, which aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(40):
        n = int(rng.integers(1, 30))
        x = rng.standard_normal((n + 20, n))
        a = x.T @ x / 10 + np.eye(n) * 0.1
        a = (a + a.T) / 2
        before = a.copy()
        low = cholesky(a)
        check_array(low, np.linalg.cholesky(a), tolerance=1e-8, what=f"case {i}")
        check_array(a, before, what="a, which you mustn't change,")
        check(low is not a, "return a new matrix")
