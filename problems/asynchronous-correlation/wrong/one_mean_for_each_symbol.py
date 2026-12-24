import numpy as np
import pandas as pd


def _sample(ticks: pd.DataFrame, symbols: list[str], grid: pd.DatetimeIndex, max_age: pd.Timedelta) -> np.ndarray:
    """The price at each grid time (row) of each symbol (column), or NaN if it's missing or too old."""
    wanted = pd.DataFrame({"time": grid.repeat(len(symbols)), "symbol": pd.Series(symbols * len(grid), dtype="str")})
    ordered = ticks[["time", "symbol", "price"]].sort_values("time", kind="stable")
    found = pd.merge_asof(wanted, ordered, on="time", by="symbol", tolerance=max_age)
    return found["price"].to_numpy().reshape(len(grid), len(symbols))


def correlations(ticks: pd.DataFrame, grid: pd.DatetimeIndex,
                 max_age: pd.Timedelta, min_overlap: int) -> pd.DataFrame:
    """The correlation of each pair of symbols, over the grid times when both have a return."""
    symbols = sorted(ticks["symbol"].unique())
    if not symbols:
        return pd.DataFrame(dtype="float64")
    returns = np.diff(np.log(_sample(ticks, symbols, grid, max_age)), axis=0)

    # In each matrix, [i, j] is a sum over the times when both i and j have a return.
    present = (~np.isnan(returns)).astype("float64")
    centred = returns - np.array([c[~np.isnan(c)].mean() if (~np.isnan(c)).any() else 0.0 for c in returns.T])
    x = np.nan_to_num(centred)
    n = present.T @ present
    total = x.T @ present            # of i
    squares = (x * x).T @ present    # of i
    products = x.T @ x

    with np.errstate(divide="ignore", invalid="ignore"):
        covariance = products
        variance = squares
        result = covariance / np.sqrt(variance * variance.T)
    result = np.where((n >= min_overlap) & (variance > 0) & (variance.T > 0), np.clip(result, -1, 1), np.nan)
    return pd.DataFrame(result, index=symbols, columns=symbols)
