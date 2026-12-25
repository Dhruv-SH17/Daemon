import numpy as np


def stock_paths(spot: float, drift: float, vol: float, years: float, normals: np.ndarray) -> np.ndarray:
    """Geometric Brownian motion, one row for each path, starting with `spot`."""
    paths, steps = normals.shape
    dt = years / steps
    moves = (drift - vol * vol / 2) * dt + vol * np.sqrt(dt) * normals
    logs = np.zeros((paths, steps + 1))
    np.cumsum(moves, axis=1, out=logs[:, 1:])
    return spot * np.exp(logs)
