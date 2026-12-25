## Task

This report shows how much each trader traded, and what they paid in fees. The totals are too high for some traders. The query is in the editor. Fix it.

```sql
CREATE TABLE orders (order_id INTEGER PRIMARY KEY, trader TEXT NOT NULL);
CREATE TABLE fills  (fill_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL, price REAL NOT NULL, qty INTEGER NOT NULL);
CREATE TABLE fees   (fee_id INTEGER PRIMARY KEY, order_id INTEGER NOT NULL, amount REAL NOT NULL);
```

## Requirements

- Return one row for each trader in `orders`, sorted by `trader`.
- `notional` is the total of price times quantity over all their fills, or 0 if there are none.
- `fees` is the total of all their fees, or 0 if there are none.
- An order can have any number of fills and any number of fees, including none. Two fees on an order can be for the same amount, and both count.

## Example

Ann has one order, with fills of 100 at 10.0 and 100 at 11.0, and two fees of 1.0 each. The answer is a `notional` of 2100.0 and `fees` of 2.0. The query in the editor gives 4200.0 and 4.0.
