The four bugs, and the check that finds each one:

1. **No trades.** `trades[0]` reads past the end of an empty vector. Always try the empty input.
2. **The low starts at 0.** No price is below 0, so the low never changes. Look at the starting value of every running minimum and maximum.
3. **A trade on the boundary.** `>` keeps a trade at `start + width` in the old bar. Try a value exactly on every limit.
4. **The last bar is lost.** Bars are only saved when the next one begins. Ask what's still held when the loop ends.

The solution avoids three of them by its shape. It works out each trade's own bar start, opens a bar in the output when that changes, and updates the bar in place. There's no "current bar" to initialise or to flush.

**Say it aloud:** "Before I run this, I'll trace the example, then no trades, one trade, and a trade exactly on the boundary."
