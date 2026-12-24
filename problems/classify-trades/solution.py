import numpy as np
import pandas as pd


def classify(trades: pd.DataFrame, quotes: pd.DataFrame) -> pd.DataFrame:
    """Returns trades with bid, ask and side (1 for a buy, -1 for a sell, 0 for unknown)."""
    # Stable sorts keep the order of rows with equal times. `row` leads back to the original order.
    left = trades.assign(row=np.arange(len(trades))).sort_values("time", kind="stable")
    right = quotes[["time", "symbol", "bid", "ask"]].sort_values("time", kind="stable")
    df = pd.merge_asof(left, right, on="time", by="symbol", allow_exact_matches=False)

    # The sign of the last price change is the same as comparing with the last different price.
    change = np.sign(df.groupby("symbol")["price"].diff())
    tick = change.where(change != 0).groupby(df["symbol"]).ffill()

    against_quote = np.sign(2 * df["price"] - (df["bid"] + df["ask"]))  # NaN without a quote
    side = against_quote.where(against_quote.notna() & (against_quote != 0), tick)
    df["side"] = side.fillna(0).astype("int8")
    df[["bid", "ask"]] = df[["bid", "ask"]].astype("float64")

    df = df.sort_values("row").drop(columns="row")
    df.index = trades.index
    return df
