import pandas as pd


def time_weighted_spread(quotes: pd.DataFrame, end: pd.Timestamp) -> pd.Series:
    """Each symbol's average spread, weighted by how long each quote was in force."""
    raise NotImplementedError  # TODO
