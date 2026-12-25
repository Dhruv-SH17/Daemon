## Prerequisites

- Grouping and NULL: [queries and grouping](/learn/sql-queries)
- Left joins and fan-out: [joins](/learn/sql-joins)
- `row_number`: [window functions](/learn/sql-window-functions)

## Task

Write the report that each desk gets at the end of the day, for orders placed on **2026-01-05**.

```sql
CREATE TABLE traders (trader_id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, desk TEXT NOT NULL);
CREATE TABLE orders (
    order_id  INTEGER PRIMARY KEY,
    trader_id INTEGER NOT NULL REFERENCES traders,
    qty       INTEGER NOT NULL,             -- above 0
    placed_at TEXT NOT NULL                 -- such as '2026-01-05 09:30:00'
);
CREATE TABLE fills (
    fill_id  INTEGER PRIMARY KEY,
    order_id INTEGER NOT NULL REFERENCES orders,
    price    REAL NOT NULL,                 -- above 0
    qty      INTEGER NOT NULL               -- above 0
);
```

## Requirements

Return one row for **every desk** in `traders`, including desks with no orders that day:

| Column | Contents |
|---|---|
| `desk` | |
| `orders` | How many orders its traders placed that day |
| `complete` | How many of those are completely filled |
| `fill_rate` | Filled quantity divided by ordered quantity, from 0 to 1. NULL if there are no orders |
| `notional` | Total of price times quantity over the fills of those orders, or 0 |
| `top_trader` | The name of the trader with the highest notional. NULL if the desk's notional is 0 |

- Sort by `notional`, highest first, then by `desk`.
- If traders tie for the highest notional, `top_trader` is the first name alphabetically.
- An order can have several fills, or none, and is never overfilled. All of an order's fills count, whenever they happened.

## Constraints

- SQLite 3.46, in one query. CTEs (`WITH`) are welcome.

## Example

Ann and Bob are on the `Rates` desk, and Cy is on `Index`. On the day, Ann orders 100 and gets 60 at 10.0 and 40 at 11.0. Bob orders 100 and gets nothing. Cy does nothing.

| desk | orders | complete | fill_rate | notional | top_trader |
|---|---|---|---|---|---|
| Rates | 2 | 1 | 0.5 | 1040.0 | Ann |
| Index | 0 | 0 | NULL | 0 | NULL |

## Why this matters

Banks run on reports like this, and interviewers use them because each easy mistake gives a believable number. Joining orders to fills and then adding up the order quantity counts it once for each fill. A filter in the wrong place hides the desk that did nothing, which may be the one somebody is asking about.
