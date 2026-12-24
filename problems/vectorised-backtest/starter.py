import numpy as np
import pandas as pd


def backtest(prices: pd.DataFrame, weights: pd.DataFrame, cost_bps: float) -> pd.DataFrame:
    """Daily gross return, cost, net return and equity for target weights set at each close."""
    raise NotImplementedError  # TODO
