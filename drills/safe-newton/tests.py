import math
from harness import check, check_close, check_eq, check_raises, sample, test
from solution import solve


def run(f, df, lo, hi, most=100):
    """Calls solve, and checks where and how often it calls f."""
    calls = 0

    def inside(x):
        check(lo <= x <= hi, f"called at {x!r}, which is outside [{lo}, {hi}]")

    def counted(x):
        nonlocal calls
        calls += 1
        inside(x)
        return f(x)

    def slope(x):
        inside(x)
        return df(x)
    x = solve(counted, slope, lo, hi)
    check(calls <= most, f"called f {calls} times, and the limit is {most}")
    return x


@sample("the example, quickly")
def _():
    check_close(run(lambda x: x * x - 2, lambda x: 2 * x, 0, 2, most=15), math.sqrt(2), 1e-9)


@sample("the same sign at both ends")
def _():
    check_raises(ValueError, solve, lambda x: x * x + 1, lambda x: 2 * x, -1, 2)


@test("a root at an end")
def _():
    check_eq(solve(lambda x: x - 1, lambda x: 1, 1, 5), 1)
    check_eq(solve(lambda x: x - 5, lambda x: 1, 1, 5), 5)


@test("a function that isn't defined outside the interval")
def _():
    check_close(run(lambda x: math.log(x) + 3, lambda x: 1 / x, 0.001, 100), math.exp(-3), 1e-9)


@test("a slope of 0 at the first point")
def _():
    check_close(run(lambda x: x ** 3 - 12 * x + 5 + 11, lambda x: 3 * x * x - 12, -9, 5), -4.0, 1e-9)


@test("flat almost everywhere")
def _():
    check_close(run(lambda x: math.atan(50 * (x - 3)), lambda x: 50 / (1 + 2500 * (x - 3) ** 2), -900, 800), 3.0, 1e-9)
    check_close(run(lambda x: math.tanh(x - 7.25), lambda x: 1 / math.cosh(min(x - 7.25, 300)) ** 2 if abs(x - 7.25) < 300 else 0.0, -1000, 1000), 7.25, 1e-9)


@test("falling functions")
def _():
    check_close(run(lambda x: 5 - math.exp(x), lambda x: -math.exp(x), -20, 20), math.log(5), 1e-9)


@test("an implied volatility with almost no vega at the start")
def _():
    def normal(x):
        return 0.5 * math.erfc(-x / math.sqrt(2))

    def call(vol):
        d = (math.log(100 / 160) + vol * vol / 8) / (vol * 0.5)
        return 100 * normal(d) - 160 * normal(d - vol * 0.5)

    def vega(vol):
        d = (math.log(100 / 160) + vol * vol / 8) / (vol * 0.5)
        return 100 * 0.5 * math.exp(-d * d / 2) / math.sqrt(2 * math.pi)
    target = call(0.45)
    check_close(run(lambda v: call(v) - target, vega, 0.01, 5), 0.45, 1e-9)
