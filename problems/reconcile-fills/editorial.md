## Approach

1. Number the rows of each id with `groupby("exec_id").cumcount()`. The id and the number together are unique in each table.
2. Merge on both, with `how="outer"` and `indicator`. The new column says `left_only`, `right_only` or `both`.
3. Compare the fields. With four of them there are only 16 possible texts, so give each field a bit, and look the text up. Joining strings row by row works too, but is several times slower.
4. Keep the rows that are on one side only, or have at least one difference.

## The trap in the join

If an id appears twice on both sides, a merge on the id alone returns **four** rows: each of ours with each of the broker's. Nothing fails. You get two false breaks, and totals that are double. After any merge, compare the row count with what you expect, or pass `validate="one_to_one"`, which raises an error if a key is repeated.

## Other details

- After an outer merge, the integer columns are `float64`, as they hold NaN for the missing rows. That's harmless here, but it isn't for ids above 2^53, which floats can't all hold.
- NaN is different from everything, so a missing row "differs" in each field. That's why the comparison is limited to pairs.
- Never compare prices with `==` when they come from two systems. One may have rounded.

## Complexity

O(n) for the join, plus the sort.

## Follow-up questions

- **What do you do with each kind of break?** An extra fill is the most urgent, because you have a position that your system doesn't know about. A missing one may only be late. Check the exchange's own record.
- **What if the broker's report has no ids?** Match on symbol, side, price and size, using the nearest time. Then allow a group of our fills to match one of theirs, as brokers often combine them.
- **Is a daily check enough?** No. Good systems also get a copy of each fill directly from the exchange, a drop copy, and compare during the day.
