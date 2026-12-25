## Task

List every order that still has quantity left to fill.

```sql
CREATE TABLE orders (order_id INTEGER PRIMARY KEY, symbol TEXT NOT NULL, qty INTEGER NOT NULL);
CREATE TABLE fills  (fill_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL REFERENCES orders, qty INTEGER NOT NULL);
```

## Requirements

- Return the columns `order_id`, `filled` and `remaining`, sorted by `order_id`.
- `filled` is the total quantity of the order's fills, or 0 if it has none.
- `remaining` is the order's quantity minus `filled`. Leave out orders where it's 0. Orders are never overfilled.

## Example

Order 1 is for 100 with fills of 60 and 40. Order 2 is for 100 with a fill of 30. Order 3 is for 50 with no fills.

| order_id | filled | remaining |
|---|---|---|
| 2 | 30 | 70 |
| 3 | 0 | 50 |
