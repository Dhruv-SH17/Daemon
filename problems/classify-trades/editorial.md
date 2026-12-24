## Approach

1. Number the rows of `trades`, so that you can get back to their order, then sort both tables by time. Use a **stable** sort, which keeps rows with equal times in their original order.
2. `merge_asof` with `by="symbol"` finds the latest quote for each trade. `allow_exact_matches=False` makes it strictly earlier. Among quotes with equal times it takes the last.
3. Compare `2 * price` with `bid + ask`. That avoids dividing, so the midpoint test is exact.
4. For the tick test, take the change from the previous trade of the symbol. The last change that wasn't 0 has the same sign as the comparison with the last different price, because every trade since then had this same price. So replace zeros with NaN, and `ffill` within each symbol.
5. Put the rows back in order.

## Mistakes to avoid

- **`allow_exact_matches` left at its default of `True`.** The trade is then compared with a quote that it may have caused.
- **An unstable sort.** `sort_values` uses quicksort for a single column unless you say otherwise, so rows with equal times can swap.
- **Joining back by index.** The index isn't unique here. Assigning `trades.index` at the end works because the rows are already in the right order.
- **Different time units.** In pandas 3, `merge_asof` refuses to join `datetime64[us]` with `datetime64[ns]`. Convert one with `.astype`.

## How good is the method?

It's a guess. Studies of markets where the true side is known have mostly found it right for somewhere between 75% and 90% of trades, and less often for those inside the spread. If your feed gives the side that was resting in the book, as ITCH does, use that instead.

## Complexity

O((n + m) log(n + m)) for the sorts, and the join itself is one pass.

## Follow-up questions

- **The two feeds have clocks that differ by a few microseconds. What happens?** Trades near a quote change get the wrong side. Estimate the offset, or use sequence numbers from one feed.
- **What if a quote is an hour old?** Pass `tolerance` to `merge_asof`, and treat older quotes as missing.
- **How would you do it live?** Keep the latest quote and the last change for each symbol in a dictionary, and update them as events arrive.
