import numpy as np
from harness import best_ms, check, check_array, check_close, check_eq, metric, perf, sample, test
from solution import worst_drawdown


def slow(values):
    best, high, high_at = (0.0, 0, 0), values[0], 0
    for i, v in enumerate(values):
        if v > high:
            high, high_at = v, i
        if 1 - v / high > best[0]:
            best = (1 - v / high, high_at, i)
    return best


def same(values):
    x = np.array(values, dtype=float)
    before = x.copy()
    got = worst_drawdown(x)
    check_eq([type(v).__name__ for v in got], ["float", "int", "int"], "the types returned")
    depth, peak, trough = slow(before.tolist())
    check_close(got[0], depth, 1e-12, "depth")
    check_eq((got[1], got[2]), (peak, trough), "(peak, trough)")
    check_array(x, before, what="equity, which you mustn't change,")


@sample("the example")
def _():
    same([100, 120, 90, 130, 104])


@sample("values that never fall")
def _():
    check_eq(worst_drawdown(np.array([1.0, 1.0, 2.0])), (0.0, 0, 0))


@test("the highest value of all comes after the worst fall")
def _():
    same([100, 50, 500, 400])
    same([64, 32, 128, 64, 256, 128])


@test("repeated peaks and troughs give the first of each")
def _():
    same([8, 16, 16, 4, 8, 4, 16, 4])
    same([5])
    same([5, 5, 5])


@test("random series match a loop")
def _():
    rng = np.random.default_rng(1)
    for _ in range(300):
        same(np.exp(rng.normal(0, 0.1, rng.integers(1, 60)).cumsum()))


@perf("1,000,000 values")
def _():
    x = np.exp(np.random.default_rng(2).normal(0, 0.001, 1_000_000).cumsum())
    values = x.tolist()
    ms, slow_ms = best_ms(lambda: worst_drawdown(x)), best_ms(lambda: slow(values))
    metric("yours", ms, "ms")
    metric("a Python loop", slow_ms, "ms")
    check(ms * 2 < slow_ms, "too slow: it must be at least twice as fast as the loop")
