import numpy as np


def stock_paths(spot: float, drift: float, vol: float, years: float, normals: np.ndarray) -> np.ndarray:
    """Geometric Brownian motion, one row for each path, starting with `spot`."""
    raise NotImplementedError  # TODO
