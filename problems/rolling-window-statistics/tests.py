import numpy as np
from harness import best_ms, check, check_array, metric, perf, sample, test
from solution import rolling_stats

NAN = np.nan


def slow(x, window, min_count):
    """One window at a time."""
    mean, variance = np.full(len(x), NAN), np.full(len(x), NAN)
    for i in range(len(x)):
        w = x[max(0, i - window + 1):i + 1]
        w = w[~np.isnan(w)]
        if len(w) >= min_count and len(w):
            mean[i] = w.mean()
            if len(w) >= 2:
                variance[i] = w.var(ddof=1)
    return mean, variance


def compare(x, window, min_count):
    before = x.copy()
    got = rolling_stats(x, window, min_count)
    check(isinstance(got, tuple) and len(got) == 2, "expected a tuple of two arrays")
    check_array(x, before, what="x, which you mustn't change,")
    for name, a, e in zip(("mean", "variance"), got, slow(x, window, min_count)):
        what = f"{name} (n = {len(x)}, window = {window}, min_count = {min_count})"
        check(isinstance(a, np.ndarray) and a.dtype == np.float64, f"{what} must be a float64 array")
        check(a.shape == e.shape, f"{what} | expected shape {e.shape}, got {a.shape}")
        check_array(np.isnan(a), np.isnan(e), what=f"isnan of {what}")
        bad = np.flatnonzero(np.abs(a - e) > 1e-6)
        if len(bad):
            check(False, f"{what}[{bad[0]}] | expected {e[bad[0]]}, got {a[bad[0]]}")


@sample("the example")
def _():
    mean, variance = rolling_stats(np.array([1.0, 2.0, NAN, 4.0]), 3, 2)
    check_array(mean, [NAN, 1.5, 1.5, 3.0], what="mean")
    check_array(variance, [NAN, 0.5, 0.5, 2.0], what="variance")


@sample("one value is enough for a mean, but not a variance")
def _():
    mean, variance = rolling_stats(np.array([5.0, NAN, NAN, 7.0]), 2, 1)
    check_array(mean, [5.0, 5.0, NAN, 7.0], what="mean")
    check_array(variance, [NAN, NAN, NAN, NAN], what="variance")


@test("empty, all missing, and windows longer than the array")
def _():
    compare(np.array([]), 3, 1)
    compare(np.full(5, NAN), 3, 1)
    compare(np.array([1.0, 3.0, 8.0]), 10, 2)
    compare(np.array([1.0, 3.0, 8.0]), 2, 3)
    compare(np.array([4.0]), 1, 1)


@test("random arrays match one window at a time")
def _():
    rng = np.random.default_rng(1)
    for _ in range(300):
        x = rng.normal(0, 5, rng.integers(1, 60))
        x[rng.random(len(x)) < rng.choice([0, 0.2, 0.7])] = NAN
        compare(x, int(rng.integers(1, 20)), int(rng.integers(1, 6)))


@test("values around 1,000,000 stay accurate")
def _():
    rng = np.random.default_rng(2)
    x = 1e6 + np.clip(rng.normal(0, 1, 5000).cumsum(), -45, 45)
    x[rng.random(len(x)) < 0.1] = NAN
    for window in (2, 20, 1000):
        compare(x, window, 2)


@test("a flat stretch has no variance, and never a negative one")
def _():
    x = np.concatenate((1e6 + np.random.default_rng(3).normal(0, 20, 500).clip(-45, 45), np.full(500, 1e6 + 0.1)))
    _, variance = rolling_stats(x, 10, 2)
    check(np.nanmin(variance) >= 0, f"a variance is negative: {np.nanmin(variance)}")
    compare(x, 10, 2)


@perf("300,000 values with a window of 20,000")
def _():
    x = 100 + np.random.default_rng(4).normal(0, 1, 300_000)

    def loop():  # only 3,000 of the 300,000 windows
        for i in range(20_000, 23_000):
            w = x[i - 19_999:i + 1]
            np.nanmean(w), np.nanvar(w)
    slow_ms = best_ms(loop, 1)
    start = best_ms(lambda: rolling_stats(x[:40_000], 20_000, 2), 1)  # so that a slow answer fails early
    check(start < slow_ms, "too slow: the time seems to grow with the window")
    ms = best_ms(lambda: rolling_stats(x, 20_000, 2))
    metric("yours", ms, "ms")
    metric("one window at a time, for 1% of them", slow_ms, "ms")
    check(ms < slow_ms, "too slow: the time seems to grow with the window")
