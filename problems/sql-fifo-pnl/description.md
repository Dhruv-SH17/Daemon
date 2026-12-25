## Prerequisites

- Running totals: [window functions](/learn/sql-window-functions)
- Joining on a range: [joins](/learn/sql-joins)

## Task

A **lot** is the shares from one purchase. Under **first in, first out** (FIFO), a sale closes the oldest shares still held. Show which purchases each sale closed, and the profit on each.

```sql
CREATE TABLE fills (
    fill_id INTEGER PRIMARY KEY,    -- fills happened in this order
    symbol  TEXT NOT NULL,
    side    TEXT NOT NULL,          -- 'B' for buy, 'S' for sell
    qty     INTEGER NOT NULL,       -- above 0
    price   REAL NOT NULL
);
```

## Requirements

- Return one row for each pair of a sell and a buy that it closes at least partly:

| Column | Contents |
|---|---|
| `symbol` | |
| `sell_id` | The `fill_id` of the sell |
| `buy_id` | The `fill_id` of the buy |
| `qty` | How many shares of that buy this sell closed |
| `pnl` | `qty * (sell price - buy price)` |

- Match each symbol separately.
- Sort by `sell_id`, then `buy_id`.
- Nobody sells shares they don't have yet: at every point, the total sold is at most the total bought.

## Constraints

- SQLite 3.46, in one query.
- A recursive query that handles one fill at a time is allowed, but it isn't needed.

## Example

| fill_id | symbol | side | qty | price |
|---|---|---|---|---|
| 1 | ABC | B | 100 | 10.0 |
| 2 | ABC | B | 100 | 11.0 |
| 3 | ABC | S | 150 | 12.0 |

| symbol | sell_id | buy_id | qty | pnl |
|---|---|---|---|---|
| ABC | 3 | 1 | 100 | 200.0 |
| ABC | 3 | 2 | 50 | 50.0 |

## Why this matters

Tax reports and many books of record need profit by lot. Most people reach for a loop with a queue, which is what you'd write in C++ or Python. Seeing it as **overlapping ranges** turns a step-by-step process into one join. The same idea matches invoices with payments, and orders with stock.
