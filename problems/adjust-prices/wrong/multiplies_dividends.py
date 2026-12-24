import numpy as np
import pandas as pd


def _later_product(factor: pd.Series, symbol: pd.Series) -> np.ndarray:
    """For each row, the product of the factors on later rows of the same symbol."""
    return (factor[::-1].groupby(symbol).cumprod()[::-1] / factor).to_numpy()


def adjust(prices: pd.DataFrame, actions: pd.DataFrame) -> pd.DataFrame:
    """Returns prices with adj_close and adj_volume, adjusted for every later split and dividend."""
    rows = prices[["date", "symbol", "close"]].reset_index(drop=True).sort_values("date", kind="stable")
    rows["row"] = rows.index

    # One line for each symbol and ex-date
    is_split = actions["kind"] == "split"
    events = pd.DataFrame({"date": actions["date"], "symbol": actions["symbol"],
                           "split": actions["value"].where(is_split, 1.0),
                           "dividend": actions["value"].where(~is_split, 0.0)})
    events["line"] = np.arange(len(events))
    events = events.groupby(["date", "symbol", "line"], as_index=False).agg({"split": "prod", "dividend": "sum"})

    # The close before each ex-date, and the first row on or after it
    before = pd.merge_asof(events, rows[["date", "symbol", "close"]], on="date", by="symbol", allow_exact_matches=False)
    after = pd.merge_asof(events, rows[["date", "symbol", "row"]], on="date", by="symbol", direction="forward")
    events["cash"] = 1 - before["dividend"] / before["close"]
    events["row"] = after["row"]
    events = events[before["close"].notna() & events["row"].notna()]

    # Several ex-dates can share a row, if there are days without prices.
    factors = events.groupby("row")[["split", "cash"]].prod()
    table = rows[["symbol", "row"]].join(factors, on="row").fillna({"split": 1.0, "cash": 1.0})
    split = _later_product(table["split"], table["symbol"])
    cash = _later_product(table["cash"], table["symbol"])

    # Back to the order of `prices`
    order = np.argsort(table["row"].to_numpy())
    return prices.assign(adj_close=prices["close"].to_numpy() * (cash / split)[order],
                         adj_volume=prices["volume"].to_numpy() * split[order])
