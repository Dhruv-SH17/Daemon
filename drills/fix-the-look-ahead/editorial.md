Three lines use the future:

1. **`bfill` fills a missing close with a later one.** On the day itself, nobody knew it. Use `ffill`.
2. **`close.std()` is over the whole history**, including years that hadn't happened. The mean beside it is a rolling one, which makes this easy to miss. Use the same window for both.
3. **`position = signal` trades at the open on a signal from that day's close.** The close comes hours later. Shift the signal by one day.

The `shift(-1)` on the opens looks suspicious, but it's right. It measures what the position earned after it was taken. A **result** may use the future. A **decision** may not.

**How do you find these without reading every line?** Change the bars after some day, run it again, and compare the decisions before that day. Any difference is look-ahead. Another version is to run the backtest on the first half of the data, and compare it with the first half of the full run. This is worth keeping as a test in any research code, and it's what the second sample test does.

**Follow-up questions**

- *Which one matters most?* Usually the timing. The full-sample deviation changes the size of the bets, but the timing gives the strategy a day's price move for free.
- *Can you really trade at the open?* The opening auction needs the order a few minutes early, which is fine here because the signal is from the night before. A large order would move the price.

**Say it aloud:** "For each value I ask when it was known, and compare that with when the order had to be sent."
