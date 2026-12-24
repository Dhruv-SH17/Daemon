"""Backtest of a momentum strategy on daily bars.

Every day, each stock gets a score: how far its close is above its average of the last few weeks,
compared with what's normal for that stock. The strategy buys the stocks with high scores and sells
short those with low ones, in equal amounts, and only trades the most liquid stocks.

    bars = make_sample()              # or load your own
    result = run_backtest(bars, Config())
    print(format_report(result))

`bars` has one row for each stock and day, with the columns date, symbol, close and volume.
"""
from dataclasses import dataclass

import numpy as np
import pandas as pd

DAYS_PER_YEAR = 252


@dataclass(frozen=True)
class Config:
    lookback: int = 20       # days in the average that the close is compared with
    stats_window: int = 60   # days in the mean and standard deviation that make a signal into a score
    universe_size: int = 50  # how many stocks to trade
    max_score: float = 3.0   # scores beyond this are cut to it
    cost_bps: float = 5.0    # cost of trading, in hundredths of a percent of the value traded

    def __post_init__(self):
        if self.lookback < 2 or self.stats_window < 2:
            raise ValueError("windows need at least 2 days")
        if self.universe_size < 2:
            raise ValueError("the universe needs at least 2 stocks")
        if self.max_score <= 0 or self.cost_bps < 0:
            raise ValueError("max_score must be positive, and cost_bps can't be negative")


@dataclass(frozen=True)
class Result:
    weights: pd.DataFrame  # what's held of each stock (columns) from the close before each day (rows) to its own close
    returns: pd.Series     # the portfolio's return on each day, after costs
    costs: pd.Series       # the part of each day's return that was lost to costs


# ---------- Data ----------

def load_bars(file):
    """Reads bars from a CSV file with a header. Dates are written as 2024-01-31."""
    bars = pd.read_csv(file, usecols=["date", "symbol", "close", "volume"], dtype={"symbol": "str", "close": "float64", "volume": "float64"})
    bars["date"] = pd.to_datetime(bars["date"], format="%Y-%m-%d")
    return bars


def clean(bars):
    """Checks the bars and removes bad rows. Returns a new frame, sorted by date and symbol.

    The vendor sometimes sends a row twice, with the correction last. It sends zeros for bad prices.
    """
    missing = {"date", "symbol", "close", "volume"} - set(bars.columns)
    if missing:
        raise ValueError(f"missing columns: {', '.join(sorted(missing))}")
    good = bars[(bars["close"] > 0) & (bars["volume"] >= 0)]
    good = good.drop_duplicates(["date", "symbol"], keep="last")
    return good.sort_values(["date", "symbol"], ignore_index=True)


def to_tables(bars):
    """Returns closes and dollar volumes, each with a row for each day and a column for each stock.

    A stock that's halted has no row that day. It keeps its price, and has a volume of zero.
    """
    closes = bars.pivot(index="date", columns="symbol", values="close")
    volumes = bars.pivot(index="date", columns="symbol", values="volume")
    dollars = (closes * volumes).fillna(0.0)
    closes = closes.ffill()  # not bfill: a stock has no price before it was listed
    return closes, dollars


# ---------- Signal ----------

def momentum(closes, lookback):
    """How far each close is above the average of the last `lookback` closes, which include it.

    It's NaN until there are enough closes.
    """
    columns = {}
    for symbol in closes.columns:
        prices = closes[symbol]
        values = []
        for day in range(len(prices)):
            window = prices.iloc[max(0, day - lookback + 1):day + 1]
            if window.count() < lookback:
                values.append(np.nan)
            else:
                values.append(prices.iloc[day] / window.mean() - 1)
        columns[symbol] = values
    return pd.DataFrame(columns, index=closes.index).rename_axis(columns="symbol")


def to_scores(signal, config):
    """Compares each signal with the stock's own mean and standard deviation over the last `stats_window` days.

    Some stocks always move more than others. Without this, they'd have the largest positions.
    """
    recent = signal.rolling(config.stats_window)
    mean, deviation = recent.mean(), recent.std()
    scores = (signal - mean) / deviation.where(deviation > 0)
    return scores.clip(-config.max_score, config.max_score)


# ---------- Portfolio ----------

def choose_universe(dollars, size):
    """Returns a table of True and False: whether each stock can be traded on each day.

    The universe is chosen again for each month: the `size` stocks with the most dollar volume per day
    in the month before. There's nothing to choose from in the first month, so it has no universe.
    A stock that hasn't traded is never in it. Equal stocks are taken in order of their symbols.
    """
    months = dollars.index.to_period("M")
    chosen = pd.DataFrame(False, index=dollars.index, columns=dollars.columns)
    for before, month in zip(months.unique()[:-1], months.unique()[1:]):
        in_month = months == month
        average = dollars[months == before].mean()
        average = average[average > 0].sort_values(ascending=False, kind="stable")
        chosen.loc[in_month, average.index[:size]] = True
    return chosen


def to_weights(scores, universe):
    """Turns each day's scores into weights that sum to 0, with absolute values that sum to 1.

    Stocks outside the universe, or without a score, get 0. If all the scores are equal, so does everything.
    """
    weights = pd.DataFrame(0.0, index=scores.index, columns=scores.columns)
    for date in scores.index:
        row = scores.loc[date][universe.loc[date]].dropna()
        if row.empty:
            continue
        centred = row - row.mean()
        total = centred.abs().sum()
        if total > 1e-12:
            weights.loc[date, row.index] = centred / total
    return weights


def simulate(weights, closes, cost_bps):
    """Returns the portfolio's return on each day after costs, and the costs.

    Trading costs `cost_bps` of the value traded, which is the change in the weights.
    The portfolio starts with nothing.
    """
    moves = closes.pct_change(fill_method=None)
    returns, costs = [], []
    before = pd.Series(0.0, index=weights.columns)
    for date, held in weights.iterrows():
        gross = (held * moves.loc[date]).sum()
        cost = (held - before).abs().sum() * cost_bps / 10_000
        returns.append(gross - cost)
        costs.append(cost)
        before = held
    return pd.Series(returns, index=weights.index, name="return"), pd.Series(costs, index=weights.index, name="cost")


def run_backtest(bars, config=Config()):
    """Runs the whole strategy. Nothing is held until there's enough history."""
    closes, dollars = to_tables(clean(bars))
    scores = to_scores(momentum(closes, config.lookback), config)
    targets = to_weights(scores, choose_universe(dollars, config.universe_size))
    weights = targets.shift(1, fill_value=0.0)  # a target needs that day's close, so it's held from then on
    returns, costs = simulate(weights, closes, config.cost_bps)
    return Result(weights, returns, costs)


# ---------- Report ----------

def drawdown(returns):
    """The largest fall from a high, as a positive fraction. The start counts as a high."""
    if returns.empty:
        return 0.0
    wealth = (1 + returns).cumprod()
    high = wealth.cummax().clip(lower=1.0)
    return float((1 - wealth / high).max())


def sharpe(returns):
    """The mean daily return divided by its standard deviation, for a year. NaN if it can't be worked out."""
    if len(returns) < 2 or returns.std() == 0:
        return float("nan")
    return float(returns.mean() / returns.std() * np.sqrt(DAYS_PER_YEAR))


def summarise(result):
    """The figures that we compare strategies by. All of them cover every day of the backtest."""
    returns = result.returns
    turnover = result.weights.diff().fillna(result.weights).abs().sum(axis=1)
    return {
        "days": len(returns),
        "total_return": float((1 + returns).prod() - 1),
        "sharpe": sharpe(returns),
        "drawdown": drawdown(returns),
        "daily_turnover": float(turnover.mean()) if len(turnover) else 0.0,
        "total_cost": float(result.costs.sum()),
    }


def monthly_returns(returns):
    """Compounds the daily returns into one for each month. The index holds the months."""
    growth = (1 + returns).groupby(returns.index.to_period("M")).prod()
    return (growth - 1).rename("return")


def yearly_table(returns):
    """A row for each year and a column for each month. Months without data are NaN."""
    monthly = monthly_returns(returns)
    table = pd.DataFrame({"year": monthly.index.year, "month": monthly.index.month, "return": monthly.to_numpy()})
    return table.pivot(index="year", columns="month", values="return")


def by_stock(result, closes):
    """What each stock added to the return before costs, over the whole backtest, largest first."""
    moves = closes.pct_change(fill_method=None)
    return (result.weights * moves).sum().sort_values(ascending=False, kind="stable").rename("contribution")


def market_beta(returns, closes):
    """How much the portfolio moves when the market moves by 1. The market is the average of all the stocks.

    Weights that sum to zero should keep it small. NaN if the market didn't move.
    """
    market = closes.pct_change(fill_method=None).mean(axis=1)
    both = pd.DataFrame({"portfolio": returns, "market": market}).dropna()
    variance = both["market"].var()
    if len(both) < 2 or variance == 0:
        return float("nan")
    return float(both["portfolio"].cov(both["market"]) / variance)


def worst_days(returns, n=5):
    """The `n` days with the lowest returns, worst first. Equal ones are in order of date."""
    return returns.sort_values(kind="stable").head(n)


def information_coefficient(scores, closes):
    """How well each day's scores put the stocks in the order of their next day's returns.

    It's the correlation of the two sets of ranks: 1 is perfect, and 0 is no better than chance. The last
    day has no next day, so it's NaN. This is for studying a signal, and nothing here is used for trading.
    """
    following = closes.pct_change(fill_method=None).shift(-1)
    known = scores.notna() & following.notna()
    a = scores.where(known).rank(axis=1)
    b = following.where(known).rank(axis=1)
    a = a.sub(a.mean(axis=1), axis=0)
    b = b.sub(b.mean(axis=1), axis=0)
    size = np.sqrt((a ** 2).sum(axis=1) * (b ** 2).sum(axis=1))
    return ((a * b).sum(axis=1) / size.where(size > 0)).rename("ic")


def compare(bars, configs):
    """Runs the backtest for each named config. Returns a table with a row for each name."""
    return pd.DataFrame({name: summarise(run_backtest(bars, config)) for name, config in configs.items()}).T


def format_report(result):
    """The report as text, for the research notes."""
    figures = summarise(result)
    lines = [
        f"Days            {figures['days']}",
        f"Total return    {figures['total_return']:.1%}",
        f"Sharpe ratio    {figures['sharpe']:.2f}",
        f"Drawdown        {figures['drawdown']:.1%}",
        f"Daily turnover  {figures['daily_turnover']:.1%}",
        f"Costs           {figures['total_cost']:.1%}",
        "",
        "Month      Return",
    ]
    for month, value in monthly_returns(result.returns).items():
        lines.append(f"{month}  {value:8.2%}")
    return "\n".join(lines)


# ---------- Sample data ----------

def make_sample(stocks=40, days=300, seed=0, halted=0.01):
    """Random prices, for trying things out. Nothing in them can be predicted.

    A few stocks are listed later than the others, and stocks are sometimes halted for a day.
    """
    rng = np.random.default_rng(seed)
    dates = pd.bdate_range("2024-01-01", periods=days)
    volatility = rng.uniform(0.01, 0.03, stocks)
    moves = rng.normal(0.0, 1.0, (days, stocks)) * volatility
    closes = rng.uniform(20, 200, stocks) * np.exp(np.cumsum(moves, axis=0))
    # Some months are busier than others for each stock.
    busy = np.exp(rng.normal(0.0, 0.7, (days // 21 + 1, stocks)))[np.arange(days) // 21]
    volumes = (rng.uniform(1e5, 1e6, stocks) * busy * rng.uniform(0.5, 1.5, (days, stocks))).round()
    listed = np.where(rng.random(stocks) < 0.15, rng.integers(0, days // 2, stocks), 0)
    present = (np.arange(days)[:, None] >= listed) & (rng.random((days, stocks)) >= halted)
    day, stock = np.nonzero(present)
    symbols = np.array([f"S{i:03d}" for i in range(stocks)])
    return pd.DataFrame({"date": dates[day], "symbol": symbols[stock], "close": closes[day, stock].round(4), "volume": volumes[day, stock]})
