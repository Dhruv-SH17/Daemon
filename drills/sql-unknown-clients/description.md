## Task

Some orders have no client recorded, and market orders have no limit price. Summarise every order that **isn't known to be from ACME**.

```sql
CREATE TABLE orders (
    order_id    INTEGER PRIMARY KEY,
    client      TEXT,             -- NULL if unknown
    qty         INTEGER NOT NULL,
    limit_price REAL              -- NULL for a market order
);
```

## Requirements

Always return exactly one row, with these columns:

- `orders`: how many orders aren't from the client `ACME`. An order with an unknown client counts.
- `priced`: how many of those have a limit price.
- `avg_limit`: the average limit price of those that have one, or NULL if none do.
- `market_share`: the fraction of those orders that are market orders, from 0 to 1, or NULL if there are no orders.

## Example

| client | limit_price |
|---|---|
| ACME | 10.0 |
| NULL | 20.0 |
| ZEN | NULL |
| ZEN | 40.0 |
| NULL | NULL |

The result is 4, 2, 30.0, 0.5.
