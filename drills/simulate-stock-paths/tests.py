import math
import numpy as np
from harness import check_array, check_close, check_eq, sample, test
from solution import stock_paths


@sample("the example")
def _():
    check_array(stock_paths(100, 0.05, 0.2, 1, np.array([[0.0]])), [[100, 100 * math.exp(0.03)]])


@sample("two steps")
def _():
    a = 50 * math.exp(-0.08 + 0.4)
    check_array(stock_paths(50, 0.0, 0.4, 2, np.array([[1.0, -1.0]])), [[50, a, a * math.exp(-0.08 - 0.4)]])


@test("no volatility")
def _():
    check_array(stock_paths(10, 0.1, 0.0, 3, np.ones((2, 3))), [[10 * math.exp(0.1 * k) for k in range(4)]] * 2)


@test("the mean and the median")
def _():
    z = np.random.default_rng(1).standard_normal((200_000, 4))
    z = np.vstack([z, -z])
    end = stock_paths(100, 0.05, 0.4, 2, z)[:, -1]
    check_close(end.mean() / (100 * math.exp(0.1)), 1, 0.01, "mean, relative to spot * exp(drift * years)")
    check_close(np.median(end) / (100 * math.exp(0.1 - 0.16)), 1, 0.01, "median, relative to its true value")


@test("random inputs match a loop")
def _():
    rng = np.random.default_rng(2)
    for i in range(20):
        paths, steps = rng.integers(1, 6, 2)
        spot, drift, vol, years = rng.uniform(10, 200), rng.uniform(-0.1, 0.1), rng.uniform(0, 0.8), rng.uniform(0.1, 3)
        z = rng.standard_normal((paths, steps))
        before, want, dt = z.copy(), [], years / steps
        for row in z:
            path = [spot]
            for x in row:
                path.append(path[-1] * math.exp((drift - vol ** 2 / 2) * dt + vol * math.sqrt(dt) * x))
            want.append(path)
        got = stock_paths(spot, drift, vol, years, z)
        check_eq(got.shape, (paths, steps + 1), "shape")
        check_array(got, want, what=f"case {i}")
        check_array(z, before, what="normals, which you mustn't change,")
