import numpy as np
import pandas as pd

ZONE = "America/New_York"
OPEN = pd.Timedelta(hours=9, minutes=30)
LENGTH = pd.Timedelta(hours=6, minutes=30)


def session_bars(trades: pd.DataFrame, minutes: int) -> pd.DataFrame:
    """Bars of `minutes` minutes for each session from 09:30 to 16:00, New York time."""
    width = pd.Timedelta(minutes=minutes)
    count = LENGTH // width

    # Without its zone, a local time can be split into a date and a time of day by plain arithmetic.
    local = trades["time"].dt.tz_localize(None) - pd.Timedelta(hours=5)
    date = local.dt.normalize()
    since_open = local - date - OPEN
    df = pd.DataFrame({"date": date, "bar": since_open // width, "price": trades["price"], "size": trades["size"]})
    df = df[(since_open >= pd.Timedelta(0)) & (since_open <= LENGTH)]
    df["bar"] = df["bar"].clip(upper=count - 1)  # the closing auction

    every = pd.MultiIndex.from_product([df["date"].unique(), np.arange(count)], names=["date", "bar"])
    bars = df.groupby(["date", "bar"]).agg(
        open=("price", "first"), high=("price", "max"), low=("price", "min"), close=("price", "last"),
        volume=("size", "sum"), trades=("size", "count")).reindex(every)

    bars["close"] = bars.groupby("date")["close"].ffill()
    for column in ("open", "high", "low"):
        bars[column] = bars[column].fillna(bars["close"])
    bars[["volume", "trades"]] = bars[["volume", "trades"]].fillna(0).astype("int64")

    start = bars.index.get_level_values("date") + OPEN + bars.index.get_level_values("bar") * width
    bars.index = pd.DatetimeIndex(start).as_unit("ns").tz_localize(ZONE).rename("time")
    return bars
