import numpy as np


def worst_drawdown(equity: np.ndarray) -> tuple[float, int, int]:
    """The depth of the largest fall from a peak, and the positions of the peak and the trough."""
    drawdown = 1 - equity / np.maximum.accumulate(equity)
    trough = int(np.argmax(drawdown))
    peak = int(np.argmax(equity[:trough + 1]))
    return float(drawdown[trough]), peak, trough
