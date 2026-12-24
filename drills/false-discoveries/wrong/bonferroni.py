import numpy as np


def discoveries(p_values: np.ndarray, q: float) -> np.ndarray:
    return p_values <= q / max(int((~np.isnan(p_values)).sum()), 1)
