import numpy as np
import pandas as pd

FIELDS = ("symbol", "side", "price", "size")


def _prepare(fills: pd.DataFrame) -> pd.DataFrame:
    """Adds the number of each row within its id, and its cash flow."""
    return fills.assign(occurrence=fills.groupby("exec_id").cumcount(),
                        cash=-fills["side"] * fills["price"] * fills["size"])


def reconcile(ours: pd.DataFrame, broker: pd.DataFrame, tolerance: float) -> pd.DataFrame:
    """Lists the fills that are missing, extra or different in the broker's table."""
    df = _prepare(ours).merge(_prepare(broker), on="exec_id", how="outer",
                              suffixes=("", "_broker"), indicator="where")
    df["occurrence"] = df["occurrence"].fillna(df["occurrence_broker"]).astype("int64")
    df = df.sort_values(["exec_id", "occurrence"], ignore_index=True)
    both = df["where"] == "both"

    # One bit for each field that differs, then a table of the 16 possible texts
    code = np.zeros(len(df), dtype=np.int64)
    for bit, name in enumerate(FIELDS):
        if name == "price":
            differs = (df["price"] - df["price_broker"]).abs() > tolerance
        else:
            differs = df[name] != df[f"{name}_broker"]
        code += (both & differs).to_numpy() * (1 << bit)
    texts = [",".join(f for bit, f in enumerate(FIELDS) if k >> bit & 1) for k in range(16)]
    df["fields"] = pd.Series(np.array(texts, dtype=object)[code], index=df.index, dtype="str")

    status = np.select([df["where"] == "left_only", df["where"] == "right_only"], ["missing", "extra"], "mismatch")
    df["status"] = pd.Series(status, index=df.index, dtype="str")
    df["cash"] = df["cash_broker"].fillna(0.0) - df["cash"].fillna(0.0)

    breaks = df[~both | (code > 0)]
    return breaks[["exec_id", "occurrence", "status", "fields", "cash"]].reset_index(drop=True)
