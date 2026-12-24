import numpy as np
from harness import check, check_array, check_eq, sample, test
from solution import autocorrelations, significant_lags


def slow(x, max_lag):
    x = [float(v) for v in x]
    m = sum(x) / len(x)
    bottom = sum((v - m) ** 2 for v in x)
    return [sum((x[t] - m) * (x[t - k] - m) for t in range(k, len(x))) / bottom for k in range(1, max_lag + 1)]


@sample("the example")
def _():
    x = np.array([1, -1, 1, -1, 1, -1, 1, -1])
    check_array(autocorrelations(x, 3), [-0.875, 0.75, -0.625])
    check_eq(significant_lags(x, 3), [1, 2])


@sample("a rising series, and a mean that isn't zero")
def _():
    check_array(autocorrelations(np.array([1.0, 2.0, 3.0, 4.0]), 3), [0.25, -0.3, -0.45])
    check_eq(significant_lags(np.array([1.0, 2.0, 3.0, 4.0]), 3), [])


@test("a constant series has no autocorrelation")
def _():
    check_array(autocorrelations(np.full(7, 0.1), 4), [np.nan] * 4)
    check_eq(significant_lags(np.full(7, 0.1), 4), [])


@test("two values")
def _():
    check_array(autocorrelations(np.array([5.0, 7.0]), 1), [-0.5])


@test("the bounce between bid and ask shows up at lag 1 only")
def _():
    rng = np.random.default_rng(3)
    trades = 100 + 0.01 * np.cumsum(rng.standard_normal(4000)) + 0.02 * rng.choice([-1, 1], 4000)
    r = autocorrelations(np.diff(trades), 5)
    check(-0.5 < r[0] < -0.35, f"lag 1 should be about -0.44, got {r[0]}")
    check_eq(1 in significant_lags(np.diff(trades), 5), True, "lag 1 is significant")


@test("random series match a loop, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(60):
        n = int(rng.integers(2, 80))
        x = rng.integers(-5, 6, n) if i % 3 == 0 else rng.normal(3, 2, n).cumsum() if i % 3 == 1 else rng.normal(3, 2, n)
        if (x == x[0]).all():
            continue
        before, k = x.copy(), int(rng.integers(1, n))
        want = slow(x, k)
        check_array(autocorrelations(x, k), want, what=f"case {i}")
        lags = significant_lags(x, k)
        check_eq(lags, [j + 1 for j, r in enumerate(want) if abs(r) > 2 / n ** 0.5], f"case {i}, lags")
        check(all(type(j) is int for j in lags), "the lags must be plain ints")
        check_array(x, before, what="x, which you mustn't change,")
