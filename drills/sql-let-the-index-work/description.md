## Task

The query in the editor lists the orders that ACME placed in January 2026. There's an index on `(client, placed_at)`, but the query still reads every order that ACME has ever placed. Rewrite it so that it only reads January's.

```sql
CREATE TABLE orders (
    order_id  INTEGER PRIMARY KEY,
    client    TEXT NOT NULL,
    placed_at TEXT NOT NULL,      -- such as '2026-01-05 09:30:00'
    qty       INTEGER NOT NULL
);
CREATE INDEX orders_by_client_time ON orders (client, placed_at);
```

## Requirements

- Return exactly the same rows as before: `order_id`, `placed_at` and `qty`, sorted by `placed_at`, then `order_id`.
- The plan must search the index by both `client` and a range of `placed_at`.
- `placed_at` always has the format shown, so comparing two as text compares the times.

## Example

`EXPLAIN QUERY PLAN` for the query as it stands shows `(client=?)`. Yours should show `(client=? AND placed_at>? AND placed_at<?)`.
