NULL means "unknown", so comparing it with anything gives NULL, not true or false. `WHERE client <> 'ACME'` therefore drops every order with an unknown client, without any warning. `IS DISTINCT FROM` treats NULL as an ordinary value. `client <> 'ACME' OR client IS NULL` works everywhere, including older databases.

- Aggregates skip NULLs, so `avg(limit_price)` is right as it stands. `avg(coalesce(limit_price, 0))` would count market orders as orders at a price of 0.
- Two integers divide as integers, so `2 / 4` is 0. Multiplying by `1.0` first avoids that.
- `nullif(x, 0)` turns 0 into NULL. SQLite gives NULL for a division by 0 anyway, but PostgreSQL raises an error.

**Say it aloud:** "This column can be NULL, so I need to decide what a missing value means here."
