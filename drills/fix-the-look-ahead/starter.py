import pandas as pd


def backtest(bars: pd.DataFrame, lookback: int, cost_bps: float) -> pd.DataFrame:
    """Daily mean reversion: sell after an unusual rise, and buy after an unusual fall."""
    close = bars["close"].bfill()
    z = (close - close.rolling(lookback).mean()) / close.std()

    signal = pd.Series(0.0, index=bars.index)
    signal[z > 1] = -1.0
    signal[z < -1] = 1.0

    # Held from today's open to the next one.
    position = signal
    move = bars["open"].shift(-1) / bars["open"] - 1

    gross = (position * move).fillna(0.0)
    cost = position.diff().fillna(position).abs() * cost_bps / 10_000
    return pd.DataFrame({"signal": signal, "position": position, "gross": gross, "cost": cost, "net": gross - cost})
