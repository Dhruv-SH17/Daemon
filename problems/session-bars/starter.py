import numpy as np
import pandas as pd

ZONE = "America/New_York"


def session_bars(trades: pd.DataFrame, minutes: int) -> pd.DataFrame:
    """Bars of `minutes` minutes for each session from 09:30 to 16:00, New York time."""
    raise NotImplementedError  # TODO
