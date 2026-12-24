import numpy as np
import pandas as pd


def correlations(ticks: pd.DataFrame, grid: pd.DatetimeIndex,
                 max_age: pd.Timedelta, min_overlap: int) -> pd.DataFrame:
    """The correlation of each pair of symbols, over the grid times when both have a return."""
    raise NotImplementedError  # TODO
