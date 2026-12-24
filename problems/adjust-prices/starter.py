import numpy as np
import pandas as pd


def adjust(prices: pd.DataFrame, actions: pd.DataFrame) -> pd.DataFrame:
    """Returns prices with adj_close and adj_volume, adjusted for every later split and dividend."""
    raise NotImplementedError  # TODO
