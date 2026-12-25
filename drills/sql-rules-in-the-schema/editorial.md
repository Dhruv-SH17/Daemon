Checks in one program protect the database from that program only. A constraint protects it from all of them, including tomorrow's repair script.

- **`CHECK` lets NULL through**, because "unknown" isn't false. That's a nuisance for `qty`, which needs `NOT NULL` as well. For `limit_price`, it's exactly right.
- **`UNIQUE (client, client_ref)`** also makes retries safe. If a client sends an order twice after a timeout, the second is refused.
- **The foreign key** stops a fill for an order that doesn't exist, and stops the deletion of an order that has fills.
- **`STRICT`** is only needed in SQLite. PostgreSQL and MySQL's strict mode refuse the wrong type anyway.

A foreign key doesn't create an index on `fills.order_id`, in SQLite or PostgreSQL. You'd normally add one, since every delete from `orders` has to look there.

Some rules don't fit in a constraint, such as "fills never exceed the order's quantity", because they span rows. They need a trigger, or a transaction that locks the order first.
