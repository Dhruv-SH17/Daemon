import pandas as pd


def time_weighted_spread(quotes: pd.DataFrame, end: pd.Timestamp) -> pd.Series:
    """Each symbol's average spread, weighted by how long each quote was in force."""
    quotes = quotes.dropna(subset=["bid", "ask"])
    until = quotes.groupby("symbol")["time"].shift(-1).fillna(end)
    spread = quotes["ask"] - quotes["bid"]
    seconds = (until - quotes["time"]).dt.total_seconds().where(spread.notna(), 0.0)

    parts = pd.DataFrame({"symbol": quotes["symbol"], "weighted": spread * seconds, "seconds": seconds})
    total = parts.groupby("symbol").sum()
    return (total["weighted"] / total["seconds"].where(total["seconds"] > 0)).rename("spread")
