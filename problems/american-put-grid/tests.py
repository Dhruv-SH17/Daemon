import math
import numpy as np
from harness import best_ms, check, check_array, check_eq, metric, perf, sample, test
from solution import put_prices


def european(spot, strike, rate, vol, years):
    d = (math.log(spot / strike) + (rate + vol * vol / 2) * years) / (vol * math.sqrt(years))
    normal = lambda x: 0.5 * math.erfc(-x / math.sqrt(2))
    return strike * math.exp(-rate * years) * normal(vol * math.sqrt(years) - d) - spot * normal(-d)


def tree(spot, strike, rate, vol, years, steps):
    dt = years / steps
    up = math.exp(vol * math.sqrt(dt))
    p = (math.exp(rate * dt) - 1 / up) / (up - 1 / up)
    discount = math.exp(-rate * dt)
    prices = spot * up ** (2.0 * np.arange(steps + 1) - steps)
    values = np.maximum(strike - prices, 0)
    for k in range(steps, 0, -1):
        prices = prices[:-1] * up
        values = np.maximum(discount * (p * values[1:] + (1 - p) * values[:-1]), strike - prices)
    return float(values[0])


def american(*args):
    return (tree(*args, 1500) + tree(*args, 1501)) / 2


def compare(spots, strike, rate, vol, years, is_american):
    spots = np.array(spots, dtype=float)
    before = spots.copy()
    got = put_prices(spots, strike, rate, vol, years, is_american)
    check_array(spots, before, what="spots, which you mustn't change,")
    check_eq(np.shape(got), spots.shape, "shape")
    exact = american if is_american else european
    for spot, price in zip(spots, got):
        want = exact(spot, strike, rate, vol, years)
        check(abs(price - want) <= 0.0003 * strike, f"spot {spot:g}, strike {strike:g}, rate {rate:g}, vol {vol:g}, {years:g} years, "
              f"{'American' if is_american else 'European'}: expected {want:.4f} to within {0.0003 * strike:.3f}, got {price:.4f}")


@sample("the example, European")
def _():
    compare([100], 100, 0.05, 0.2, 1, False)


@sample("the example, American")
def _():
    compare([100], 100, 0.05, 0.2, 1, True)


@test("European puts across the range of inputs")
def _():
    for strike, rate, vol, years in ((100, 0.0, 0.1, 0.1), (50, 0.08, 0.1, 2), (200, 0.03, 0.6, 2), (100, 0.08, 0.6, 0.1), (120, 0.05, 0.3, 0.5)):
        compare(np.linspace(0.5, 1.5, 21) * strike, strike, rate, vol, years, False)


@test("American puts across the range of inputs")
def _():
    for strike, rate, vol, years in ((100, 0.08, 0.1, 0.1), (50, 0.08, 0.1, 2), (200, 0.08, 0.6, 2), (100, 0.02, 0.3, 1)):
        compare(np.linspace(0.5, 1.5, 9) * strike, strike, rate, vol, years, True)


@test("with a rate of 0, exercising early gains nothing")
def _():
    spots = np.array([70.0, 100.0, 130.0])
    a, e = put_prices(spots, 100, 0.0, 0.3, 1, True), put_prices(spots, 100, 0.0, 0.3, 1, False)
    check_array(a, e, tolerance=0.01, what="American prices")


@test("spots in any order, with repeats")
def _():
    compare([120, 80, 120, 50, 150, 80], 100, 0.05, 0.25, 0.5, False)


@perf("2,000 spots")
def _():
    spots = np.linspace(50, 150, 2000)
    ms = best_ms(lambda: put_prices(spots, 100, 0.05, 0.25, 1, True), 2)
    metric("time", ms, "ms")
    check(ms < 3000, "too slow: use one grid for all the spots")
