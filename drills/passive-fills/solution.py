import numpy as np


def passive_fills(price: int, quantity: int, ahead: int,
                  trade_prices: np.ndarray, trade_sizes: np.ndarray) -> np.ndarray:
    """Shares bought in each trade by a buy order that rests behind `ahead` shares."""
    at_price = np.cumsum(np.where(trade_prices == price, trade_sizes, 0))
    total = np.clip(at_price - ahead, 0, quantity)
    total[np.logical_or.accumulate(trade_prices < price)] = quantity
    return np.diff(total, prepend=0)
