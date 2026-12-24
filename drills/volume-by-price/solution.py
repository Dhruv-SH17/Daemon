import numpy as np


def volume_by_price(price: np.ndarray, size: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """Each price that occurs, in rising order, and the total size traded at it."""
    prices, where = np.unique(price, return_inverse=True)
    volumes = np.zeros(len(prices), dtype=np.int64)
    np.add.at(volumes, where, size)
    return prices, volumes
