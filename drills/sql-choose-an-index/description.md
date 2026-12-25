## Task

A chart runs this query thousands of times a day, on a table with hundreds of millions of rows:

```sql
SELECT ts, price
FROM trades
WHERE symbol = ? AND ts >= ? AND ts < ?
ORDER BY ts;
```

```sql
CREATE TABLE trades (
    trade_id INTEGER PRIMARY KEY,
    symbol   TEXT NOT NULL,
    ts       INTEGER NOT NULL,
    price    REAL NOT NULL,
    size     INTEGER NOT NULL
);
```

Write a `CREATE INDEX` statement for it.

## Requirements

- Create exactly one index on `trades`, with any name. Don't change the table.
- The query must **search** the index by both the symbol and the time range.
- It must not sort, because the rows already come out in order.
- It must be answered from the index alone, which SQLite calls a **covering index**.
- Don't put a column in the index if this query doesn't use it.

The tests read the output of `EXPLAIN QUERY PLAN`.
