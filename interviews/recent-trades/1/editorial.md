A queue of trades and two running sums. Old trades leave from the front, and take their share of the sums with them.

One call can remove many trades, but each trade is only removed once, so n calls cost O(n) in total. That's amortised O(1).

**Integers matter here.** With `double`, adding and later subtracting the same number doesn't always bring you back to where you were, and after millions of trades the error shows. With integer ticks the sums are exact, and there's one division at the end.

**Expire in `add` as well.** If nobody calls `vwap` for an hour, the queue would otherwise hold an hour of trades.
