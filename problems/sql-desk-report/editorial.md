## Approach

Work up through the levels, and say what one row means at each step:

1. **One row for each order.** Fills are added up here, so nothing after this can be counted twice.
2. **One row for each trader.** Starting from `traders` with a left join keeps those who did nothing.
3. **One row for each desk.** The top trader is the one numbered 1 within the desk.

`max(CASE WHEN place = 1 ... THEN name END)` picks one value from a group. Only one row gives a name and the rest give NULL, which `max` ignores.

## The details

- **The day.** `placed_at >= '2026-01-05' AND placed_at < '2026-01-06'` can use an index on `placed_at`. `date(placed_at) = '2026-01-05'` can't.
- **Where the filter goes.** Here it's inside the first CTE, where every row is an order. In a query that starts from `traders`, a `WHERE` on `orders.placed_at` would remove the quiet desks. It would have to go in the `ON`.
- **`count(o.order_id)`** counts orders. `count(*)` would give 1 for a trader with none, since the left join still makes a row.
- **`fill_rate`** divides the totals. An average of each order's own rate would treat an order for 1 share like an order for 10,000.

## Follow-up questions

- **How would you make it faster on years of data?** An index on `orders (placed_at)`, and one on `fills (order_id)`. Then only one day's orders and fills are read.
- **How would you check it?** Compare the total notional over all desks with a direct sum over the day's fills. If the two differ, a join has added or lost rows.
- **What if traders move between desks?** Store the desk with dates, `valid_from` and `valid_to`, and join on the day too. Otherwise old reports change when someone moves.
