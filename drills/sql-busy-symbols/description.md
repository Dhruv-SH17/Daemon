## Task

Write a query that summarises the trades of **2026-01-05** by symbol.

```sql
CREATE TABLE trades (
    trade_id  INTEGER PRIMARY KEY,
    symbol    TEXT NOT NULL,
    price     REAL NOT NULL,
    size      INTEGER NOT NULL,   -- above 0
    traded_on TEXT NOT NULL       -- such as '2026-01-05'
);
```

## Requirements

- Return the columns `symbol`, `trades` (how many), `volume` (total size) and `vwap` (the average price, weighted by size).
- Only include symbols whose volume that day was **1,000 or more**.
- Sort by `volume`, largest first. Equal volumes are in alphabetical order of symbol.

## Example

| symbol | price | size | traded_on |
|---|---|---|---|
| AAA | 10.0 | 600 | 2026-01-05 |
| AAA | 12.0 | 600 | 2026-01-05 |
| BBB | 50.0 | 900 | 2026-01-05 |
| BBB | 51.0 | 900 | 2026-01-06 |

The result is one row: `AAA`, 2, 1200, 11.0.
