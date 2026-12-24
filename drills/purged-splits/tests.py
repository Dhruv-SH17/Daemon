import numpy as np
from harness import check, check_array, check_eq, sample, test
from solution import purged_kfold, walk_forward


def same(got, want, what):
    check_eq(len(got), len(want), f"{what}: number of splits")
    for i, ((a, b), (c, d)) in enumerate(zip(got, want)):
        for part, x, y in (("train", a, c), ("test", b, d)):
            check_array(x, np.array(y, dtype=int), what=f"{what}, split {i}, {part}")
            check(np.issubdtype(x.dtype, np.integer), f"{what}, split {i}, {part}: the rows must be integers")


def clean(i, block, horizon):
    """Whether row i's label shares no day with any label in the block."""
    days = set(range(i + 1, i + horizon + 1))
    return all(days.isdisjoint(range(j + 1, j + horizon + 1)) for j in block)


def slow_walk(n, train_size, test_size, horizon):
    splits, start = [], 0
    while start + test_size <= n:
        block = list(range(start, start + test_size))
        train = [i for i in range(start) if clean(i, block, horizon)][-train_size:]
        if len(train) == train_size:
            splits.append((train, block))
            start += test_size
        else:
            start += 1
    return splits


def slow_kfold(n, folds, horizon, embargo):
    splits, start = [], 0
    for k in range(folds):
        block = list(range(start, start + n // folds + (k < n % folds)))
        start = block[-1] + 1
        ok = [i for i in range(n) if i not in block and clean(i, block, horizon)]
        splits.append(([i for i in ok if i < block[0]] + [i for i in ok if i > block[-1]][embargo:], block))
    return splits


@sample("walk-forward: the example")
def _():
    same(walk_forward(10, 4, 2, 2), [([0, 1, 2, 3], [5, 6]), ([2, 3, 4, 5], [7, 8])], "walk_forward(10, 4, 2, 2)")


@sample("k-fold: the example")
def _():
    same(purged_kfold(10, 2, 2, 1), [([7, 8, 9], [0, 1, 2, 3, 4]), ([0, 1, 2, 3], [5, 6, 7, 8, 9])], "purged_kfold(10, 2, 2, 1)")


@test("one-day labels don't overlap, so nothing is purged")
def _():
    same(walk_forward(6, 2, 2, 1), [([0, 1], [2, 3]), ([2, 3], [4, 5])], "walk_forward(6, 2, 2, 1)")
    same(purged_kfold(5, 2, 1, 0), [([3, 4], [0, 1, 2]), ([0, 1, 2], [3, 4])], "purged_kfold(5, 2, 1, 0)")


@test("too few rows")
def _():
    same(walk_forward(6, 4, 2, 2), [], "walk_forward(6, 4, 2, 2)")
    same(walk_forward(7, 4, 2, 2), [([0, 1, 2, 3], [5, 6])], "walk_forward(7, 4, 2, 2)")
    same(walk_forward(0, 1, 1, 1), [], "walk_forward(0, 1, 1, 1)")


@test("a training set can be empty")
def _():
    same(purged_kfold(4, 2, 9, 0), [([], [0, 1]), ([], [2, 3])], "purged_kfold(4, 2, 9, 0)")


@test("a middle block is purged on both sides")
def _():
    train, block = purged_kfold(1000, 5, 10, 5)[2]
    check_eq((int(block[0]), int(block[-1])), (400, 599), "test block")
    check_eq(len(train), 777, "training rows")


@test("random splits match a check of every pair of labels")
def _():
    rng = np.random.default_rng(1)
    for _ in range(150):
        n, a, b, h = (int(v) for v in rng.integers([1, 1, 1, 1], [45, 12, 8, 7]))
        same(walk_forward(n, a, b, h), slow_walk(n, a, b, h), f"walk_forward({n}, {a}, {b}, {h})")
        n, e = n + 1, int(rng.integers(0, 6))
        k = int(rng.integers(2, min(n, 9) + 1))
        same(purged_kfold(n, k, h, e), slow_kfold(n, k, h, e), f"purged_kfold({n}, {k}, {h}, {e})")
