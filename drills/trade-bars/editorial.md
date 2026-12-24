Each trade belongs to the bar that starts at its time rounded down to a multiple of the interval. Aligning to the clock, rather than to the first trade, means that everyone who builds one-minute bars gets the same ones.

Keep the sum of price times quantity as an integer. It's exact, so the only rounding is in the final division.

VWAP is also a benchmark. A trader who must buy a lot during a day is often judged on whether their average price beat the day's VWAP.

**Say it aloud:** "VWAP weights each price by how much traded there, so one large trade counts for more than many tiny ones."
