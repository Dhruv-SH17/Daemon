import numpy as np


def passive_fills(price: int, quantity: int, ahead: int,
                  trade_prices: np.ndarray, trade_sizes: np.ndarray) -> np.ndarray:
    """Shares bought in each trade by a buy order that rests behind `ahead` shares."""
    raise NotImplementedError  # TODO
