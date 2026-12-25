A wrong report can be run again. A position that was updated twice is much harder to put right. This lesson is about writing data: making changes that can't be left half done, and designing tables that refuse bad rows.

[Databases and storage](/learn/databases-and-storage) covers isolation levels, write skew and the write-ahead log. Here you put them to use.

## All or nothing

```sql
BEGIN;
UPDATE accounts SET cash = cash - 500 WHERE id = 1;
UPDATE accounts SET cash = cash + 500 WHERE id = 2;
COMMIT;
```

If the program dies between the two updates, the first is undone. `ROLLBACK` undoes it on purpose. Without `BEGIN`, each statement is a transaction by itself.

Keep transactions **short**. While one is open, it may hold locks that others wait for. Never wait for a user, or call another service, in the middle of one.

## Two at once

Two programs both do this:

```
read the position     -> 100
work out 100 + 10
write 110
```

If both read before either writes, one change is lost. This is a **lost update**. There are four ways to prevent it:

| Way | How | When |
|---|---|---|
| One statement | `SET qty = qty + 10` | Whenever the sum can be written in SQL |
| Lock first | `SELECT ... FOR UPDATE`, then write | You must work something out in code, and conflicts are common |
| Check on writing | `UPDATE ... SET qty = 110, version = 8 WHERE id = 1 AND version = 7` | Conflicts are rare |
| Serialisable isolation | The database refuses one of them | The rule covers several rows |

The third is called **optimistic locking**. If it changes no rows, someone else got there first, so read again and retry. It's compare-and-swap, as in [atomics](/learn/atomics-and-ordering), but for a row.

With serialisable isolation, expect some transactions to fail, and **retry the whole transaction**, including its reads.

SQLite allows only one writer at a time, and has no `FOR UPDATE`. If a transaction reads, then tries to write after someone else has, it fails with "database is locked". Start with `BEGIN IMMEDIATE` if you're going to write.

**Deadlock** happens in databases too: one transaction locks row A then B, and another B then A. The database notices, and cancels one. The fix is the usual one: always lock in the same order.

## Doing something exactly once

Messages get repeated. A client sends an order again after a timeout, or a program restarts and reads the same file. The database can make a repeat harmless:

```sql
INSERT INTO fills (fill_id, order_id, qty, price)
VALUES (:id, :order, :qty, :price)
ON CONFLICT (fill_id) DO NOTHING;
```

A unique key turns "have I seen this?" into something the database guarantees. Checking with a `SELECT` first leaves a gap where another program can insert the same row.

If a message changes several tables, record its id **in the same transaction** as the changes. Then both are saved or neither is.

`ON CONFLICT ... DO UPDATE` inserts a row or updates the one that's there, which is called an **upsert**:

```sql
INSERT INTO positions (symbol, qty) VALUES ('ABC', 50)
ON CONFLICT (symbol) DO UPDATE SET qty = positions.qty + excluded.qty;
```

`excluded` is the row you tried to insert.

## Store each fact once

Suppose that each trade also stores its trader's desk. When Ann moves desk, a thousand rows need changing, and if some are missed, the table contradicts itself. **Normalising** means that each fact lives in one place:

| Table | Key | Columns |
|---|---|---|
| `traders` | `trader_id` | name, desk |
| `orders` | `order_id` | trader_id, symbol, side, qty |
| `fills` | `fill_id` | order_id, price, qty |

The test: every column should describe **the key, the whole key, and nothing but the key**. `desk` describes the trader, not the trade.

Sometimes you copy a fact on purpose, for speed or because it must not change. A trade should keep the fee rate that applied that day, not look up today's. That's a different fact: "the rate then". Say why when you do it.

For history, add rows instead of overwriting them. Orders with a table of **events** (new, filled, cancelled) can always show how they got to where they are. The current state is then a summary that you can rebuild.

## Let the database refuse bad rows

| Constraint | Stops |
|---|---|
| `NOT NULL` | Missing values |
| `CHECK (qty > 0)` | Impossible values. NULL gets through, because the test isn't false |
| `UNIQUE (client, client_ref)` | Duplicates, except rows with a `NULL` in the key |
| `REFERENCES orders` | Fills for an order that doesn't exist |
| `PRIMARY KEY` | Two rows for the same thing |

Checks in your code protect against your code. Constraints protect against every program, now and later. SQLite has one exception: it ignores `REFERENCES` unless each connection first runs `PRAGMA foreign_keys = ON`.

Choose types with the same care: integers in the smallest unit, or `NUMERIC`, for money. Store times in UTC, with their precision in the column name or the documentation.

## Changing a live table

Schema changes run while the old program is still in use. Do it in steps that work with both versions:

1. Add the new column, allowing NULL.
2. Release code that writes both the old and the new column.
3. Fill in old rows, in small batches.
4. Release code that reads the new column.
5. Stop writing the old column, then drop it.

## Common mistakes

- **Read, calculate, write** with no lock or version check.
- **A long transaction** around slow work.
- **Building SQL from strings.** `"... WHERE name = '" + name + "'"` lets the input change the query, which is SQL injection. Pass values as parameters.
- **Not retrying** after a deadlock or a serialisation failure.
- **Believing a `CHECK` covers NULL.**

## In an interview

For schema design, start with the things and how many of each belong to the other: "One order has many fills, so the fill holds the order's id." Then give the keys, the constraints and the queries you expect, because they decide the indexes. For anything that updates, ask yourself aloud: "What if this runs twice? What if two run at once? What if it stops halfway?"
