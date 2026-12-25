## Task

New fills wait in `new_fills`. Write a script that adds them to `positions`, then removes them.

```sql
CREATE TABLE positions (
    symbol     TEXT PRIMARY KEY,
    qty        INTEGER NOT NULL,
    updated_at INTEGER NOT NULL
);
CREATE TABLE new_fills (
    fill_id   INTEGER PRIMARY KEY,
    symbol    TEXT NOT NULL,
    side      TEXT NOT NULL,      -- 'B' for buy, 'S' for sell
    qty       INTEGER NOT NULL,   -- above 0
    filled_at INTEGER NOT NULL
);
```

## Requirements

- Add bought quantity to `positions.qty`, and subtract sold quantity. A symbol with no row yet starts from 0. Keep the row even if the result is 0.
- For each symbol in the batch, set `updated_at` to the latest `filled_at` in the batch. Fills never go back in time, so it's never earlier than the old value. Leave other symbols alone.
- `new_fills` must be empty afterwards.
- It must be **all or nothing**. If any statement fails, both tables must be as they were once the connection rolls back or closes. So the script must start and commit its own transaction.
- Running it again with no new fills changes nothing.

You can use several statements.

## Example

`positions` has `ABC` with 100. The batch buys 50 ABC, sells 20 ABC and buys 10 XYZ. Afterwards, `ABC` has 130 and `XYZ` has 10.
