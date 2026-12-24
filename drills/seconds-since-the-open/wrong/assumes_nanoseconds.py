import pandas as pd


def seconds_since_open(time: pd.Series) -> pd.Series:
    """Seconds since 09:30 in New York, on each time's own New York date."""
    local = time.dt.tz_convert("America/New_York").dt.tz_localize(None)  # the time on the wall clock
    opened = local.dt.normalize() + pd.Timedelta(hours=9, minutes=30)
    return (local - opened).astype("int64").where(time.notna()) / 1e9
