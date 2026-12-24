import pandas as pd


def add_returns(df: pd.DataFrame) -> pd.DataFrame:
    """Adds `ret`, the return since the previous price of the same symbol."""
    rows = df.reset_index(drop=True).sort_values("time", kind="stable")
    ret = rows["price"] / rows.groupby("symbol")["price"].shift(1) - 1
    return df.assign(ret=ret.sort_index().to_numpy())
