import numpy as np


def volume_by_price(price: np.ndarray, size: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """Each price that occurs, in rising order, and the total size traded at it."""
    prices, where = np.unique(price, return_inverse=True)
    volumes = np.bincount(where, weights=size, minlength=len(prices)).astype(np.int64)
    return prices, volumes
