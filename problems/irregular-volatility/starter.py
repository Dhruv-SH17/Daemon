import numpy as np
import pandas as pd


def ewm_volatility(prices: pd.Series, halflife: pd.Timedelta,
                   max_gap: pd.Timedelta, horizon: pd.Timedelta) -> pd.Series:
    """The volatility over `horizon` after each price, with weights that halve every `halflife`."""
    raise NotImplementedError  # TODO
