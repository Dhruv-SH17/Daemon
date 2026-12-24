import numpy as np
import pandas as pd


def ewm_volatility(prices: pd.Series, halflife: pd.Timedelta,
                   max_gap: pd.Timedelta, horizon: pd.Timedelta) -> pd.Series:
    """The volatility over `horizon` after each price, with weights that halve every `halflife`."""
    row = np.flatnonzero(prices.notna())
    price = prices.to_numpy()[row]
    time = prices.index.as_unit("ns")[row]

    # Each move ends at a row. Drop those that are too long.
    r, d = np.diff(np.log(price)), np.diff(time.asi8) / 1e9
    keep = np.diff(time.asi8) <= max_gap.as_unit("ns").value
    moves = pd.DataFrame({"square": r[keep] ** 2, "length": d[keep]})
    end_row, end_time = row[1:][keep], time[1:][keep]

    variance = np.full(len(prices), np.nan)
    if len(moves):
        # Both means are divided by the same total weight, so it cancels in their ratio.
        growth = np.exp2((end_time.asi8 - end_time.asi8[0]) / halflife.as_unit("ns").value)
        mean = moves.mul(growth, axis=0).cumsum()
        variance[end_row] = mean["square"] / mean["length"].where(mean["length"] > 0)

    # With no new move, every weight shrinks by the same factor, and the ratio stays as it is.
    variance = pd.Series(variance, index=prices.index, name=prices.name).ffill()
    return np.sqrt(variance * horizon.total_seconds())
