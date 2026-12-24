import numpy as np

Split = tuple[np.ndarray, np.ndarray]  # row numbers for training, and for testing


def walk_forward(n: int, train_size: int, test_size: int, horizon: int) -> list[Split]:
    """Consecutive test blocks, each with the latest training rows that don't overlap it."""
    raise NotImplementedError  # TODO


def purged_kfold(n: int, folds: int, horizon: int, embargo: int) -> list[Split]:
    """Every block is tested once, against the rows on both sides that don't overlap it."""
    raise NotImplementedError  # TODO
