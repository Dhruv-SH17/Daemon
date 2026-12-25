## Prerequisites

- `first_value`, running counts and frames: [window functions](/learn/sql-window-functions)
- Cross joins and left joins: [joins](/learn/sql-joins)

## Task

Build one-minute bars for every symbol, with no minutes missing.

```sql
CREATE TABLE session (first_minute INTEGER NOT NULL, last_minute INTEGER NOT NULL);   -- always one row
CREATE TABLE trades (
    trade_id INTEGER PRIMARY KEY,
    symbol   TEXT NOT NULL,
    ts       INTEGER NOT NULL,      -- seconds since midnight
    price    REAL NOT NULL,
    size     INTEGER NOT NULL       -- above 0
);
```

## Requirements

- Minutes are numbered from midnight, so a trade belongs to minute `ts / 60`, rounded down.
- `session` gives the first and last minute to report, both included. Ignore trades outside it completely.
- Return the columns `symbol`, `minute`, `open`, `high`, `low`, `close` and `volume`, sorted by `symbol`, then `minute`.
- Trades happen in the order of `ts`, then `trade_id`. `open` is the price of a minute's first trade, and `close` of its last.
- For a minute with no trades, all four prices are the close of the bar before it, and `volume` is 0.
- A symbol's bars start at the minute of its first trade in the session, and run to `last_minute`. A symbol with no trades in the session has no bars.

## Constraints

- SQLite 3.46, in one query. A session has up to 1,440 minutes.

## Example

The session is minutes 570 to 573. `ABC` trades at second 34265 (minute 571) at 10.0 for 100, and at second 34270 at 10.5 for 200.

| symbol | minute | open | high | low | close | volume |
|---|---|---|---|---|---|---|
| ABC | 571 | 10.0 | 10.5 | 10.0 | 10.5 | 300 |
| ABC | 572 | 10.5 | 10.5 | 10.5 | 10.5 | 0 |
| ABC | 573 | 10.5 | 10.5 | 10.5 | 10.5 | 0 |

## Why this matters

Charts, indicators and most research start from bars. A missing bar is a quiet bug: a 20-bar average over a thinly traded symbol then covers hours instead of 20 minutes. Generating a calendar and joining the facts to it is the standard way to report on things that **didn't** happen.
