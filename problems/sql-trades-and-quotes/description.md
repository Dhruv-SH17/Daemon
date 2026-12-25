## Prerequisites

- Left joins: [joins](/learn/sql-joins)
- Reading a query plan: [indexes and query plans](/learn/sql-indexes-and-plans)
- What an as-of join is: [databases and storage](/learn/databases-and-storage)

## Task

For each trade, find the quote that was in force when it happened, and how far the trade was from the middle of the market.

```sql
CREATE TABLE trades (
    trade_id INTEGER PRIMARY KEY,
    symbol   TEXT NOT NULL,
    ts       INTEGER NOT NULL,      -- milliseconds
    price    REAL NOT NULL
);
CREATE TABLE quotes (
    quote_id INTEGER PRIMARY KEY,
    symbol   TEXT NOT NULL,
    ts       INTEGER NOT NULL,      -- milliseconds
    bid      REAL NOT NULL,
    ask      REAL NOT NULL
);
CREATE INDEX quotes_by_symbol_time ON quotes (symbol, ts);
```

## Requirements

- A trade's quote is the latest one for the same symbol with a `ts` **at or before** the trade's. If several quotes share that `ts`, it's the one with the highest `quote_id`.
- If the quote is **more than 5,000 ms** older than the trade, it's stale. Treat the trade as having no quote. Exactly 5,000 ms is fine.
- Return the columns `trade_id`, `bid`, `ask` and `from_mid`, where `from_mid` is `price - (bid + ask) / 2`. All three are NULL for a trade with no quote.
- Return every trade, sorted by `trade_id`.

## Constraints

- SQLite 3.46, in one query.
- There can be 20,000 trades and 400,000 quotes. The speed test allows 10 seconds, and a good query takes well under one.

## Example

Quotes for `ABC`: at 1000, 10.0 and 10.2. At 2000, 10.1 and 10.3.

| trade | ts | price | bid | ask | from_mid |
|---|---|---|---|---|---|
| 1 | 1999 | 10.2 | 10.0 | 10.2 | 0.1 |
| 2 | 2000 | 10.2 | 10.1 | 10.3 | 0.0 |
| 3 | 999 | 10.0 | NULL | NULL | NULL |
| 4 | 7001 | 10.0 | NULL | NULL | NULL |

## Why this matters

Almost all work on execution quality starts with this join: what was the market when we traded? Tick databases have it built in (`aj` in kdb+, `ASOF JOIN` in DuckDB), but most relational databases don't, so you build it from an index and a subquery. Using the next quote instead of the last one is a look-ahead error that makes every strategy seem better than it is.
