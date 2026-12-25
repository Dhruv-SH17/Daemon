## Task

Return the most recent quote for each symbol.

```sql
CREATE TABLE quotes (
    quote_id INTEGER PRIMARY KEY,
    symbol   TEXT NOT NULL,
    ts       INTEGER NOT NULL,   -- milliseconds
    bid      REAL,               -- NULL if there are no buyers
    ask      REAL                -- NULL if there are no sellers
);
```

## Requirements

- Return the columns `symbol`, `bid` and `ask`, sorted by `symbol`, with one row for each symbol.
- The most recent quote has the highest `ts`. If several share it, take the one with the highest `quote_id`.
- `quote_id` doesn't follow time: a late quote can have a high `quote_id` and an old `ts`.
- Return the latest quote even if its bid or ask is NULL.

## Example

| quote_id | symbol | ts | bid | ask |
|---|---|---|---|---|
| 1 | ABC | 1000 | 10.0 | 10.2 |
| 2 | ABC | 2000 | 10.1 | 10.3 |
| 3 | ABC | 2000 | 10.1 | NULL |
| 4 | ABC | 1500 | 9.9 | 10.1 |

The result is `ABC`, 10.1, NULL.
