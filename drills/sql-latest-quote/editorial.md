This is the pattern to know by heart: number the rows in each group, and keep the first. It returns the whole row, it settles ties, and "the latest three" only needs `n <= 3`.

The older way joins the table to `max(ts)` for each symbol. It returns two rows when two quotes share the latest time. `rank()` has the same problem, since tied rows get the same rank.

`SELECT symbol, max(ts), max(bid)` is worse. It takes each maximum separately, so the bid and the time can come from different quotes.

**Say it aloud:** "`row_number` gives exactly one row for each group, as long as the order settles every tie."
