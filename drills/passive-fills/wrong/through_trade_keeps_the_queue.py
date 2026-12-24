import numpy as np


def passive_fills(price: int, quantity: int, ahead: int,
                  trade_prices: np.ndarray, trade_sizes: np.ndarray) -> np.ndarray:
    reached = np.cumsum(np.where(trade_prices <= price, trade_sizes, 0))
    return np.diff(np.clip(reached - ahead, 0, quantity), prepend=0)
