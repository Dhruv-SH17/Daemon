## Task

Show the position after each fill. A position is what was bought minus what was sold.

```sql
CREATE TABLE fills (
    fill_id   INTEGER PRIMARY KEY,
    trader    TEXT NOT NULL,
    symbol    TEXT NOT NULL,
    side      TEXT NOT NULL,      -- 'B' for buy, 'S' for sell
    qty       INTEGER NOT NULL,   -- above 0
    filled_at INTEGER NOT NULL    -- seconds
);
```

## Requirements

- Return the columns `fill_id` and `position`, with a row for every fill, sorted by `fill_id`.
- `position` is for that fill's trader and symbol, and includes that fill and all earlier ones.
- Fills happen in the order of `filled_at`. Fills at the same time happen in the order of `fill_id`.
- `fill_id` doesn't follow `filled_at`.
- Positions start at 0, and can go below it.

## Example

| fill_id | trader | symbol | side | qty | filled_at | position |
|---|---|---|---|---|---|---|
| 1 | Ann | ABC | B | 100 | 60 | 100 |
| 2 | Ann | ABC | S | 30 | 60 | 70 |
| 3 | Bob | ABC | S | 10 | 61 | -10 |
