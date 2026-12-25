## Approach

Three steps, each in its own CTE, because a window function's result can't be used in the same `SELECT`'s `WHERE`:

1. `lag` finds each symbol's previous close.
2. Drop the first days, join the sector and work out the return.
3. Rank within the day and sector, then keep ranks 1 and 2.

## Choosing the ranking function

For returns of 5%, 5%, 3%:

| Function | Gives | Meaning |
|---|---|---|
| `row_number` | 1, 2, 3 | A unique number. Ties are split in any order unless you settle them |
| `rank` | 1, 1, 3 | Ties share, and the next one skips |
| `dense_rank` | 1, 1, 2 | Ties share, with no skip |

Ask which one the interviewer wants. "The top two" is ambiguous when there's a tie, and noticing is part of the answer.

## The details

- **`lag` must see every row.** If you filter to one day first, there's nothing before it. `WHERE` runs before window functions.
- **Joining on `day - 1`** loses every Monday, holiday and halted day. `lag` takes the previous row, whatever its date.
- **Missing reference data.** An inner join to `symbols` hides new listings. `coalesce` after a left join covers both a missing row and a NULL sector.

## Complexity

O(n log n) for the sorts. The primary key on `(symbol, day)` already has the order that `lag` needs, so SQLite can skip one of them.

## Follow-up questions

- **What about splits?** A 2-for-1 split looks like a return of -50%. Adjust the closes first.
- **Is it safe to rank on a floating-point return?** Two returns that should be equal can differ in the last bit, which breaks the tie. Round to a sensible precision if ties matter.
