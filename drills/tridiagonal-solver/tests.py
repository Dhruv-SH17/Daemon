import random
import numpy as np
from harness import check_array, check_eq, sample, test
from solution import solve_tridiagonal


@sample("the example")
def _():
    check_array(np.array(solve_tridiagonal([1, 1], [4, 4, 4], [1, 1], [6, 12, 14])), [1, 2, 3])


@sample("one and two equations")
def _():
    check_array(np.array(solve_tridiagonal([], [4], [], [6])), [1.5])
    check_array(np.array(solve_tridiagonal([1], [3, 5], [2], [7, 11])), [1, 2])


def system(rng, n):
    lower, upper = [rng.uniform(-1, 1) for _ in range(n - 1)], [rng.uniform(-1, 1) for _ in range(n - 1)]
    return lower, [rng.choice([-1, 1]) * rng.uniform(2.5, 4) for _ in range(n)], upper, [rng.uniform(-9, 9) for _ in range(n)]


@test("random systems, which aren't changed")
def _():
    rng = random.Random(1)
    for i in range(40):
        args = system(rng, rng.randint(1, 30))
        before = [list(a) for a in args]
        got = np.array(solve_tridiagonal(*args), dtype=float)
        check_eq([list(a) for a in args], before, "the inputs, which you mustn't change")
        lower, diag, upper, rhs = map(np.array, before)
        full = np.diag(diag)
        if len(diag) > 1:
            full = full + np.diag(lower, -1) + np.diag(upper, 1)
        check_array(got, np.linalg.solve(full, rhs), tolerance=1e-8, what=f"case {i}")


@test("200,000 equations")
def _():
    lower, diag, upper, rhs = system(random.Random(2), 200_000)
    x = np.array(solve_tridiagonal(lower, diag, upper, rhs), dtype=float)
    left = np.array(diag) * x
    left[1:] += np.array(lower) * x[:-1]
    left[:-1] += np.array(upper) * x[1:]
    check_array(left, rhs, tolerance=1e-8, what="the left side of the equations")
