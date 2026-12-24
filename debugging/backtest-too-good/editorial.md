## Finding it

**Don't start with the code.** Two experiments show that something's wrong, and roughly where:

1. **Random prices.** Nothing can be predicted, so the Sharpe ratio before costs should be around zero. This gives over 30.
2. **Cut off the end.** Run it on all the days, then without the last month. The days that are in both must have the same weights. If they don't, those days depended on the future.

The second test finds the statistics and the universe, but not the largest error. Today's close is in both runs, so using it a day early changes nothing. For that one, change a single close and see which day's weights move first. The filled prices don't show up either: look at when a newly listed stock gets its first score.

**Then go through each step** and write down the last day that it needs:

| Step | Needs data up to | Used for |
|---|---|---|
| Filled prices | The day it was listed | The days before |
| Signal | Today's close | |
| Mean and standard deviation | The last day of the sample | Today |
| Universe | The end of the month | The whole month |
| Weights | Today's close | Today's return |

**For the speed**, `python -m cProfile -s cumtime` puts `momentum` at the top. It calls pandas for each stock and day, and each call costs tens of microseconds, whatever the size of the window.

## The fix

- Shift the weights by one day, once, at the end. Everything before that may use today's close.
- Use rolling statistics, last month's universe, and no `bfill`.
- Replace the loops with operations on whole tables.

On the sample data, the Sharpe ratio goes from 33 to about -1.4. There's nothing to find in random prices, so what's left is luck and the cost of trading. That's the right answer.

**Fix the bugs before the speed.** The slow version, once it's right, is what you check the fast one against.

**Why shift only once?** Shifting the scores as well is safe, but it trades on news that's a day old. That's a different strategy, and usually a worse one.

**Is `shift(-1)` in `information_coefficient` a bug?** No. It compares scores with what happened next, which is how you study a signal. It would only be wrong if a trading decision used it.

## How to prevent it

- Keep both experiments as tests, and run them for every strategy.
- Name tables by when they're known: `targets` at the close, `weights` held from then on.
- Be suspicious of `.mean()`, `.std()`, `.rank()` or `transform` on a whole column of history, and of `bfill`, `shift(-1)` and centred windows.
- Treat a result that's too good as a bug report.

## Follow-up questions

- **What other look-ahead could be in the data itself?** The list of stocks may leave out companies that failed, which is survivorship bias. Prices may be adjusted for later splits and dividends, and company figures may have been corrected after they were first published.
- **You trade at the close that the signal uses. Is that realistic?** Only roughly. Orders for the closing auction must be sent before the close is known. A stricter test trades at the next open, or uses prices from a few minutes before the close.
- **You try 200 settings and choose the best. What's wrong?** The best of 200 random strategies looks good too. Choose on one period and check on another, and report how many you tried.
- **What are the costs missing?** The change in weights as prices move, the cost of borrowing stocks to sell short, and the effect of your own trades on the price.
- **How would you make it faster still?** Convert the tables to NumPy arrays, store them by column, and compute rolling sums with `cumsum`. Watch for rounding errors that build up.

Say it aloud: "First I'd run it on random data. Then I'd remove the last month and see whether any earlier position changes. Then I'd change one close, and check that nothing held that day moves."
