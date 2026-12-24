import numpy as np

Split = tuple[np.ndarray, np.ndarray]  # row numbers for training, and for testing


def walk_forward(n: int, train_size: int, test_size: int, horizon: int) -> list[Split]:
    """Consecutive test blocks, each with the latest training rows that don't overlap it."""
    splits = []
    for start in range(train_size + horizon - 1, n - test_size + 1, test_size):
        end = start - horizon + 1  # one past the last row whose label ends by `start`
        splits.append((np.arange(end - train_size, end), np.arange(start, start + test_size)))
    return splits


def purged_kfold(n: int, folds: int, horizon: int, embargo: int) -> list[Split]:
    """Every block is tested once, against the rows on both sides that don't overlap it."""
    rows = np.arange(n)
    splits = []
    for test in np.array_split(rows, folds):
        before = rows + horizon <= test[0]
        after = rows >= test[-1] + max(horizon, 1 + embargo)
        splits.append((rows[before | after], test))
    return splits
