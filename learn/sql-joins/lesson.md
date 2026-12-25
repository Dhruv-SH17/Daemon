Data is split over several tables so that each fact is stored once. Joins put it back together. They go wrong in two ways: rows disappear, or rows are repeated. Neither gives an error, and both give believable numbers.

## What a join does

Think of a join as every row on the left paired with every row on the right, keeping the pairs where the condition is true.

```sql
SELECT o.order_id, o.symbol, f.price, f.qty
FROM orders AS o
JOIN fills  AS f ON f.order_id = o.order_id;
```

An order with 3 fills gives 3 rows. An order with none gives no rows.

So if a value appears *m* times on the left and *n* times on the right, the join gives *m × n* rows for it. NULLs never match, not even with each other.

## The kinds of join

| Join | Keeps |
|---|---|
| `JOIN` (or `INNER JOIN`) | Only pairs that match |
| `LEFT JOIN` | Pairs that match, and every left row without a match, with NULL on the right |
| `RIGHT JOIN` | The same the other way round. People usually swap the tables instead |
| `FULL JOIN` | Unmatched rows from both sides |
| `CROSS JOIN` | Every pair, with no condition |

Choose by asking: **which rows have no match, and do I want to see them?** A report of orders should show orders with no fills. A reconciliation wants a `FULL JOIN`, because both sides can have rows that the other lacks.

A `CROSS JOIN` is useful for building a complete grid, such as every symbol with every day. Left join the facts to it, and the missing days show up.

## Conditions in ON and in WHERE

For an inner join, it makes no difference where a condition goes. For a left join, it does.

```sql
-- Keeps every order, with its large fills if it has any
FROM orders AS o LEFT JOIN fills AS f ON f.order_id = o.order_id AND f.qty >= 100

-- Drops orders with no large fills
FROM orders AS o LEFT JOIN fills AS f ON f.order_id = o.order_id WHERE f.qty >= 100
```

`ON` decides what matches. `WHERE` runs afterwards, on rows where `f.qty` is NULL if nothing matched. NULL isn't at least 100, so the row goes, and the left join has become an inner join.

A condition on the **right** table belongs in `ON`. A condition on the left table usually belongs in `WHERE`.

## Fan-out

This is the mistake that interviewers look for most:

```sql
SELECT o.trader, sum(o.qty) AS ordered, sum(f.qty) AS filled
FROM orders AS o JOIN fills AS f ON f.order_id = o.order_id
GROUP BY o.trader;
```

An order for 100 with 3 fills appears 3 times, so `ordered` counts it as 300. Joining two detail tables is worse. With 3 fills and 2 fees, there are 6 rows, and both totals are wrong.

The fix is to **add up each detail table first**, so that each side has at most one row for each key:

```sql
WITH filled AS (
    SELECT order_id, sum(qty) AS qty FROM fills GROUP BY order_id
)
SELECT o.trader, sum(o.qty) AS ordered, coalesce(sum(f.qty), 0) AS filled
FROM orders AS o LEFT JOIN filled AS f ON f.order_id = o.order_id
GROUP BY o.trader;
```

Adding `DISTINCT` hides the problem instead of fixing it. `sum(DISTINCT o.qty)` counts two different orders for 100 as one.

## Rows with no match

To find orders with no fills, called an **anti-join**:

```sql
SELECT o.* FROM orders AS o
WHERE NOT EXISTS (SELECT 1 FROM fills AS f WHERE f.order_id = o.order_id);
```

A left join with `WHERE f.order_id IS NULL` gives the same rows. `NOT IN (SELECT order_id FROM fills)` does too, until one `order_id` is NULL. Then it returns nothing.

`EXISTS`, without the `NOT`, asks if there's at least one match. It never repeats a row, so prefer it to a join when you only need the test.

## Joining on something other than equality

The condition can be any test:

- **A table with itself:** each employee with their manager, or two trades in the same symbol. Give it two names.
- **A range:** `ON t.day >= f.valid_from AND t.day < f.valid_to` finds the fee rate in force on the day.
- **As-of:** the latest quote at or before each trade, which you'll build in [As-Of Join in SQL](/problems/sql-trades-and-quotes).

Range joins can be slow, since many databases can only compare every pair. An index on the range helps.

## How the database runs a join

You may be asked for the three methods:

| Method | How | Good when |
|---|---|---|
| Nested loop | For each left row, look up the right | The left is small, and the right has an index |
| Hash join | Build a hash table from the smaller side, and probe it with the other | Both are large, joined on equality |
| Merge join | Walk through both in sorted order | Both are already sorted |

PostgreSQL has all three. SQLite only has nested loops, and builds a temporary index if it needs one.

## Common mistakes

- **An inner join that drops rows** which should show as 0 or missing.
- **A `WHERE` on the right table** after a left join.
- **Adding up a column from the "one" side** after joining to the "many" side.
- **Joining on part of a key,** such as symbol without exchange. It gives extra rows for only some symbols.
- **Fixing repeats with `DISTINCT`** without finding out where they came from.

## In an interview

For each join, say how many rows on the right can match one on the left: none, one or many. "Many" is a warning about sums, and "none" about inner joins. A good habit to mention: "I'd check that the row count and the total are the same before and after the join."
