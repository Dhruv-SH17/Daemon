import numpy as np
from harness import check_array, check_close, sample, test
from solution import main_factor


def expected(returns):
    x = returns - returns.mean(axis=0)
    _, s, vt = np.linalg.svd(x, full_matrices=False)
    w = vt[0] * np.sign(vt[0].sum())
    return w, s[0] ** 2 / (s ** 2).sum()


def compare(returns, what):
    before = returns.copy()
    weights, share = main_factor(returns)
    w, s = expected(before)
    check_array(np.asarray(weights), w, tolerance=1e-7, what=f"{what}, weights")
    check_close(share, s, 1e-9, f"{what}, share")
    check_array(returns, before, what="returns, which you mustn't change,")


@sample("the example")
def _():
    z = np.array([[1.0, 1.0], [1.0, -1.0], [-1.0, 1.0], [-1.0, -1.0]]) * np.sqrt(0.75)
    returns = z @ np.array([[1.0, 0.8], [0.0, 0.6]])
    weights, share = main_factor(returns)
    check_array(np.asarray(weights), [0.5 ** 0.5] * 2, what="weights")
    check_close(share, 0.9, what="share")


@test("a large drift isn't a factor")
def _():
    rng = np.random.default_rng(2)
    noise = rng.standard_normal((200, 3)) * [3.0, 1.0, 1.0]
    compare(noise + [0.0, 50.0, 0.0], "drift")


@test("one market factor behind twenty assets")
def _():
    rng = np.random.default_rng(3)
    compare(rng.standard_normal((500, 1)) * rng.uniform(0.5, 1.5, 20) + rng.standard_normal((500, 20)) * 0.5, "market")


@test("random returns")
def _():
    rng = np.random.default_rng(4)
    for i in range(30):
        n = int(rng.integers(2, 8))
        compare(rng.standard_normal((60, 1)) * rng.uniform(1, 3, n) + rng.standard_normal((60, n)) * 0.3, f"case {i}")
