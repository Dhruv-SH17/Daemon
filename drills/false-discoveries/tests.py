import numpy as np
from harness import check, check_array, sample, test
from solution import discoveries


def slow(p, q):
    order = sorted((i for i in range(len(p)) if p[i] == p[i]), key=lambda i: p[i])
    k = max((r for r, i in enumerate(order, 1) if p[i] <= q * r / len(order)), default=0)
    return [i in order[:k] for i in range(len(p))]


def same(p, q, want, what="result"):
    p = np.array(p, dtype="float64")
    got = discoveries(p, q)
    check_array(got, np.array(want, dtype=bool), what=what)
    check(got.dtype == bool, f"{what}: expected dtype bool, got {got.dtype}")


@sample("the example")
def _():
    same([0.2, 0.025, 0.9, 0.001, 0.028], 0.05, [False, True, False, True, True])


@sample("nothing passes")
def _():
    same([0.3, 0.04, 0.6], 0.05, [False, False, False])


@test("tests that couldn't be run don't count")
def _():
    nan = np.nan
    same([nan, 0.02, nan, 0.9, nan], 0.05, [False, True, False, False, False])
    same([nan, nan], 0.05, [False, False])


@test("empty, one test, all pass, zeros and repeats")
def _():
    same([], 0.05, [])
    same([0.04], 0.05, [True])
    same([0.06], 0.05, [False])
    same([0.04, 0.045, 0.03], 0.05, [True] * 3)
    same([0.0, 1.0, 0.0], 0.01, [True, False, True])
    same([0.03, 0.03, 0.9, 0.03], 0.05, [True, True, False, True])


@test("random tests match the definition, and aren't changed")
def _():
    rng = np.random.default_rng(1)
    for i in range(300):
        n = int(rng.integers(1, 60))
        p = rng.random(n) ** rng.choice([1, 3, 6])
        p[rng.random(n) < 0.1] = np.nan
        q = float(rng.choice([0.05, 0.1, 0.25]))
        before = p.copy()
        same(p, q, slow(p, q), f"case {i}")
        discoveries(p, q)
        check_array(p, before, what="p_values, which you mustn't change,")
