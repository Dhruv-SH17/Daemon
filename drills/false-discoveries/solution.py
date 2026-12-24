import numpy as np


def discoveries(p_values: np.ndarray, q: float) -> np.ndarray:
    """Which tests to keep, limiting the false discovery rate to q (Benjamini-Hochberg)."""
    ran = np.sort(p_values[~np.isnan(p_values)])
    m = len(ran)
    passing = np.flatnonzero(ran <= q * np.arange(1, m + 1) / max(m, 1))
    if len(passing) == 0:
        return np.zeros(len(p_values), dtype=bool)
    return p_values <= ran[passing[-1]]  # NaN compares as False
