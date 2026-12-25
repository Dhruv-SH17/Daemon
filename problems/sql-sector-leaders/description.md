## Prerequisites

- `lag`, `rank` and partitions: [window functions](/learn/sql-window-functions)
- Left joins: [joins](/learn/sql-joins)

## Task

For every day and sector, find the symbols with the two best returns.

```sql
CREATE TABLE symbols (symbol TEXT PRIMARY KEY, sector TEXT);    -- sector is NULL if it isn't known
CREATE TABLE closes (
    symbol TEXT NOT NULL,
    day    TEXT NOT NULL,           -- such as '2026-01-05'
    close  REAL NOT NULL,           -- above 0
    PRIMARY KEY (symbol, day)
);
```

## Requirements

- A symbol's return for a day is `close / previous - 1`, where `previous` is its close on the **latest earlier day that it has one**. That may not be the day before.
- A symbol has no return on its first day, so leave it out of that day's ranking.
- Within each day and sector, rank by return, highest first. Symbols with equal returns share a rank, and the next rank skips: 1, 1, 3 or 1, 2, 2, 4.
- Return the rows with rank 1 or 2, including every tied symbol.
- The columns are `day`, `sector`, `place` (the rank), `symbol` and `ret`. Sort by `day`, `sector`, `place`, then `symbol`.
- A symbol in `closes` that has a NULL sector, or isn't in `symbols` at all, belongs to the sector `Unknown`. No real sector has that name.

## Constraints

- SQLite 3.46, in one query.

## Example

`AAA`, `BBB` and `CCC` are in `Tech`. They close at 10, 20 and 30 on the 5th, and 11, 22 and 30 on the 6th.

| day | sector | place | symbol | ret |
|---|---|---|---|---|
| 2026-01-06 | Tech | 1 | AAA | 0.1 |
| 2026-01-06 | Tech | 1 | BBB | 0.1 |

`CCC` is third, so nothing has rank 2.

## Why this matters

"The top N in each group" is one of the most common SQL interview questions, and the follow-up is always about ties. Comparing a row with the previous one in its group is another. This has both, along with the missing reference data that real symbol lists always have.
