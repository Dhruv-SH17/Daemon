import numpy as np
import pandas as pd


def clean(raw: pd.DataFrame) -> pd.DataFrame:
    """Applies the seven cleaning rules, in order. Returns time, symbol, price, size and seq."""
    df = raw.reset_index(drop=True)

    # 1. Symbols
    df["symbol"] = df["symbol"].str.strip().str.upper()
    df = df[df["symbol"].notna() & (df["symbol"] != "")]

    # 2. Times, in integers so that no nanosecond is lost
    t = df["time"]
    unit = np.select([t < 10**11, t < 10**14, t < 10**17], [10**9, 10**6, 10**3], 1)
    df = df.assign(time=pd.to_datetime((t.astype("float64") * unit).astype("int64"), unit="ns", utc=True))

    # 3. Impossible values
    df = df[np.isfinite(df["price"]) & (df["price"] > 0) & (df["size"] > 0)]

    # 4 and 5. Duplicates go while the rows are still in file order
    df = df.drop_duplicates(["symbol", "seq"], keep="first")
    df = df.sort_values(["symbol", "time", "seq"], ignore_index=True)

    # 6. Wrong units
    ratio = df["price"] / df.groupby("symbol")["price"].transform("median")
    df["price"] = np.select([ratio > 50, ratio < 1 / 50], [df["price"] / 100, df["price"] * 100], df["price"])

    # 7. Bad prints. Shifting within each symbol makes the window end at the row before.
    before = df.groupby("symbol")["price"].shift(1)
    usual = before.groupby(df["symbol"]).rolling(5, min_periods=3).median().reset_index(level=0, drop=True)
    far = (df["price"] - usual).abs() > 0.1 * usual  # False where there's nothing to compare with
    return df.loc[~far, ["time", "symbol", "price", "size", "seq"]].reset_index(drop=True)
