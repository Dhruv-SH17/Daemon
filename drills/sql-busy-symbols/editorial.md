`WHERE` filters rows **before** they're grouped. `HAVING` filters groups **afterwards**. The day belongs to a row, and the volume belongs to a group.

- `WHERE size >= 1000` keeps only large trades, which is a different question.
- `avg(price)` counts a trade of 1 share as much as a trade of 10,000.
- `sum(price * size)` is a `REAL` here, so the division is safe. With prices stored as integer ticks, SQLite and PostgreSQL would both round the result down. Multiply by `1.0` first.

**Say it aloud:** "`WHERE` picks rows, `GROUP BY` makes groups, `HAVING` picks groups."
