import numpy as np


def passive_fills(price: int, quantity: int, ahead: int,
                  trade_prices: np.ndarray, trade_sizes: np.ndarray) -> np.ndarray:
    fills = np.zeros(len(trade_prices), dtype="int64")
    touched = np.flatnonzero(trade_prices <= price)
    if len(touched):
        fills[touched[0]] = quantity
    return fills
