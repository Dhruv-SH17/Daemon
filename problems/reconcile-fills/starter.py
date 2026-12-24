import numpy as np
import pandas as pd


def reconcile(ours: pd.DataFrame, broker: pd.DataFrame, tolerance: float) -> pd.DataFrame:
    """Lists the fills that are missing, extra or different in the broker's table."""
    raise NotImplementedError  # TODO
