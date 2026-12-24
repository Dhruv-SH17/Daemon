import numpy as np
import pandas as pd


def classify(trades: pd.DataFrame, quotes: pd.DataFrame) -> pd.DataFrame:
    """Returns trades with bid, ask and side (1 for a buy, -1 for a sell, 0 for unknown)."""
    raise NotImplementedError  # TODO
