import pandas as pd


def _by_day(trades: pd.DataFrame, prefix: str) -> pd.DataFrame:
    """Volume and VWAP for each New York date and symbol."""
    date = trades["time"].dt.tz_convert("America/New_York").dt.tz_localize(None).dt.normalize()
    df = pd.DataFrame({"date": date, "symbol": trades["symbol"], "volume": trades["size"], "money": trades["price"]})
    totals = df.groupby(["date", "symbol"], as_index=False).sum()
    totals["vwap"] = totals["money"] / df.groupby(["date", "symbol"]).size().to_numpy()
    return totals.drop(columns="money").rename(columns={"volume": f"{prefix}_volume", "vwap": f"{prefix}_vwap"})


def summary(market: pd.DataFrame, fills: pd.DataFrame) -> pd.DataFrame:
    """Volume, VWAP and participation for each New York date and symbol."""
    df = _by_day(market, "market").merge(_by_day(fills, "our"), on=["date", "symbol"], how="outer")
    volumes = ["market_volume", "our_volume"]
    df[volumes] = df[volumes].fillna(0).astype("int64")
    df["participation"] = df["our_volume"] / df["market_volume"].where(df["market_volume"] > 0)
    return df.sort_values(["date", "symbol"], ignore_index=True)
