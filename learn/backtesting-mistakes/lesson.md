A **backtest** runs a strategy on past data to see what it would have earned. It's easy to write one that's wrong, and nearly every mistake makes the result look better. So the skill to show is suspicion.

You need [Market making and risk](/learn/market-making-and-risk) for spreads and adverse selection. [Overfitting and validation](/learn/overfitting-and-validation) covers the other great danger: trying too many ideas.

## Look-ahead

**Look-ahead** means using information before it was known. For every value, ask **when was this known**, and compare it with when the order had to be sent.

**Signal and fill on the same bar.** A signal that uses today's close can't trade before today's close. As an extreme case, take pure noise, and "predict" each day's direction from that same day's return. The yearly Sharpe ratio is 21. Shift the position by one day, and it's 0.

**Full-sample normalisation.** Suppose that you compute a z-score with the mean of the whole history, and then sell whenever the price is above it. The mean knows where the price will go. On one-year random walks, this earned an average Sharpe of 1.0, and 91% of runs made money. With the mean of the data so far, it was 0.

**Revised data.** Economic figures and company accounts are corrected later. A database usually shows the latest version, dated with the period that it describes. You need **point-in-time** data: what was published, and when.

**Timestamps.** A bar labelled 09:30 often covers 09:30 to 09:35, so it isn't known until 09:35. The exchange's timestamp is earlier than the time you'd have received the message. Two exchanges' clocks may differ by more than your edge lasts.

**Adjusted prices.** Prices before a split are scaled down so that returns are right. Those returns are fine to use. The price *levels* aren't: a rule such as "only buy stocks below 5" picks out companies whose later success led to splits. [Adjust prices](/problems/adjust-prices) builds the series.

Not every negative shift is a mistake. The *result* of a trade is allowed to use later prices. The *decision* isn't.

## Survivorship

If your list of stocks is today's index, you've left out every company that went bankrupt or was dropped. Suppose that 100 stocks existed. 90 survive and return 10%, and 10 fail and lose 70%. The survivors show 10%. The truth is `0.9 × 10 - 0.1 × 70 = 2%`. Use the list as it was on each date, and include what holders got when a stock was delisted.

## Costs

**Turnover** is how much you trade, compared with the size of the book. A strategy that trades its whole book each day at a cost of 4 **basis points** (0.04%) pays about 10% of the book a year. Always give the edge and the cost per unit traded: "It earns 5 basis points per trade, and pays 4."

The cost has several parts:

- **Fees**, and the cost of borrowing stock to sell short.
- **Half the spread**, each time you cross it. A backtest at the mid gets this for free.
- **Slippage**: the price moves between your decision and your fill.
- **Impact**: your own order pushes the price. A rough rule is `impact = daily volatility × sqrt(your size / daily volume)`, times a constant near 1. If a stock moves 2% a day, trading 1% of its volume costs about 20 basis points.

Impact sets the **capacity**, the amount of money at which the edge is used up. A strategy that's wonderful with £100,000 may be worthless with £100 million.

## Passive fills

A limit order at the bid seems to earn the spread instead of paying it. Backtests go wrong here in two ways.

**The queue.** A trade at your price doesn't mean that you were filled. Others were there first. Unless you model your place in the queue, assume that you're at the back.

**Adverse selection.** You're filled more often when you'd rather not be. Suppose that you bid half a tick below the mid, and the mid then moves one tick up or down, equally often. If it falls, you're always filled, and lose 0.5. If it rises, you're filled 40% of the time, and make 1.5.

```text
assuming every order fills:   0.5 × -0.5 + 0.5 × 1.5         =  0.50 ticks
for the fills you really get: (1 × -0.5 + 0.4 × 1.5) / 1.4   =  0.07 ticks
```

Most of the profit has gone, although nothing changed except which orders filled.

## Reading the results

**Sharpe ratio.** Multiply a daily one by `sqrt(252)`, using the returns of *every* day, including those with no position. The rule assumes that returns aren't autocorrelated. If they have positive autocorrelation, often because old prices are used for things that rarely trade, the true figure is lower. With an AR(1) coefficient of 0.2, `sqrt(252)` overstates it by about 22%.

**Drawdown** is the fall from the highest value so far. It's worse than people expect. We simulated strategies with a yearly volatility of 10% for five years. With a true Sharpe of 1, the average worst drawdown was 14%, and one run in twenty had more than 22%. A backtest with almost no drawdown isn't a sign of quality. It's a sign of a bug.

**Also look at** the profit per trade, the split by year and by stock, and the worst days. If one month or one stock made all the money, you have one observation, not a thousand.

## Reviewing a backtest that looks too good

Take the checks in order of how quickly they find problems:

1. **Trade one bar later.** A real daily signal loses a little. Look-ahead usually loses everything.
2. **Change the future.** Alter the data after some date, and run it again. Earlier decisions mustn't move.
3. **Feed it noise.** On a random walk, it should earn nothing before costs.
4. **Double the costs.** See whether the edge is wider than your uncertainty about it.
5. **Follow a few trades by hand**, starting with the most profitable. Bad prices often turn up here.
6. **Ask about the data**: which stocks, known when, and how many versions were tried.

## Common mistakes

- **Filling at the close that produced the signal.** It's an approximation at best. State it, and test the next open.
- **Dropping rows with missing prices.** You may be removing the halts and the bankruptcies.
- **Filling gaps backwards.** `bfill` copies a later price into the past.
- **Reporting the Sharpe ratio before costs.**

## In an interview

You may be handed 20 lines of pandas and asked what's wrong. Go to the shift first, then to anything computed over the whole sample, then to the costs and the choice of stocks. A good sentence is: "Before I improve it, I'd try to break it: delay the signal by a bar, and see whether the profit survives."
