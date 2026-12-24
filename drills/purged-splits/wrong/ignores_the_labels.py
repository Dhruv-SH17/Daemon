import numpy as np

Split = tuple[np.ndarray, np.ndarray]


def walk_forward(n: int, train_size: int, test_size: int, horizon: int) -> list[Split]:
    return [(np.arange(start - train_size, start), np.arange(start, start + test_size))
            for start in range(train_size, n - test_size + 1, test_size)]


def purged_kfold(n: int, folds: int, horizon: int, embargo: int) -> list[Split]:
    rows = np.arange(n)
    return [(rows[(rows < test[0]) | (rows > test[-1] + embargo)], test) for test in np.array_split(rows, folds)]
