Fills and mids are both in time order, so one index moves through `mids` once. That's the two-pointer pattern, and it does O(n + m) work. A binary search for each fill also passes, at O(n log m).

"The last value at or before a time" is called an **as-of join**. It's one of the most common operations on market data. Taking the next value instead uses a price that nobody had seen yet.

A market maker buys at the bid, so the markout at a horizon of 0 is about half the spread, and positive. If it's negative after a second, the people who sold to them knew something. That's **adverse selection**, and it's the main cost of making markets. Comparing the curve of markouts by horizon, venue or counterparty shows where it comes from.

**Say it aloud:** "The spread is what I earn at the moment of the trade. The markout is what I keep."
