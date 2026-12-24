import numpy as np
import pandas as pd


def backtest(prices: pd.DataFrame, weights: pd.DataFrame, cost_bps: float) -> pd.DataFrame:
    """Daily gross return, cost, net return and equity for target weights set at each close."""
    known = prices.ffill()
    returns = (known / known.shift(1) - 1).fillna(0.0)
    target = pd.DataFrame(weights.to_numpy(), index=prices.index, columns=prices.columns).fillna(0.0).where(known.notna(), 0.0)

    held = target.shift(1).fillna(0.0)  # decided yesterday, so it earns today's return
    gross = (held * returns).sum(axis=1)
    drifted = (held * (1 + returns)).div(1 + gross, axis=0)
    cost = (target - drifted).abs().sum(axis=1) * cost_bps / 10_000

    net = gross - cost
    result = pd.DataFrame({"gross": gross, "cost": cost, "net": net, "equity": (1 + net).cumprod()})
    return result.astype("float64")
