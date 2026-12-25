The same query can take a tenth of a millisecond or a tenth of a second, depending on one index. "This query is slow. What do you do?" is a standard interview question, and the good answer starts with looking at the plan, not with guessing.

[Databases and storage](/learn/databases-and-storage) explains how a B-tree works. This lesson is about using one well.

## Reading the plan

The database's **planner** decides how to run each query. Ask it what it chose with `EXPLAIN QUERY PLAN` in SQLite, or `EXPLAIN` in PostgreSQL. In SQLite, look for these words:

| In the plan | Meaning |
|---|---|
| `SCAN trades` | Reads every row |
| `SEARCH trades USING INDEX i (symbol=?)` | Goes straight to the matching rows |
| `USING COVERING INDEX` | Never touches the table |
| `USE TEMP B-TREE FOR ORDER BY` | Has to sort |

In PostgreSQL, `EXPLAIN ANALYZE` also runs the query, and shows the estimated and real number of rows for each step. A big difference between the two is often the cause of a bad plan. Beware that it really does run an `UPDATE` or `DELETE`.

## What an index can do

An index is a sorted copy of some columns, with a pointer to each row. Think of a list sorted by symbol, then by time within each symbol. Being sorted, it can:

- find a value, or a range of values
- return rows in order, without a sort
- answer a query by itself, if it has all the columns

Here's a query on a table of 1,000,000 trades in 1,000 symbols, with different indexes:

```sql
SELECT ts, price FROM trades
WHERE symbol = 'S7' AND ts BETWEEN 1000 AND 9000 ORDER BY ts;
```

| Index on | What happens | Time |
|---|---|---|
| None | Reads everything, then sorts | 83 ms |
| `(ts)` | Finds everyone's trades in that period, then checks each symbol | 144 ms |
| `(symbol)` | Finds about 1,000 rows, checks each time, then sorts | 1.6 ms |
| `(symbol, ts)` | Finds exactly the 96 rows, already in order | 0.16 ms |
| `(symbol, ts, price)` | The same, without visiting the table | 0.04 ms |

These are from SQLite in memory on one laptop. On a disk, the gaps are wider.

## Choosing the columns

1. **Columns tested with `=` first.** They narrow the list to one continuous stretch.
2. **Then one range or the sort column.** After a range, the order of any later column is broken up, so it can't narrow the search further.
3. **Then any other columns the query reads,** if it's worth making the index covering.

An index on `(symbol, ts)` also serves queries on `symbol` alone, so a separate index on `(symbol)` is usually wasted. It isn't made for queries on `ts` alone, because the matching rows are scattered over every symbol. Some databases can still search it once for each symbol, which is called a **skip scan**. SQLite can after `ANALYZE`, and PostgreSQL can from version 18. It only pays off when each symbol has many rows.

## When an index can't be used

The index is sorted by the column as it's stored. If you change the column, the order is no use:

| Slow | Fast |
|---|---|
| `date(ts) = '2026-01-05'` | `ts >= '2026-01-05' AND ts < '2026-01-06'` |
| `price * 100 > 5000` | `price > 50` |
| `lower(name) = 'acme'` | An index on the expression `lower(name)` |
| `name LIKE '%corp'` | Nothing simple: the start of the text is unknown |

Conditions that can use an index are called **sargable**, from "search argument".

`OR` across different columns needs an index for each side.

## When an index is slower

Notice that the index on `(ts)` lost to reading the whole table. Each match in the index needs a jump to the table for the other columns. A scan reads rows one after another, which the cache and the disk prefer.

In the same table, adding up the price where `symbol > 'S1'`, which is almost every row, took 98 ms with a scan and 1,635 ms through an index. An index pays off when it picks a **small fraction** of the rows, a few percent as a rough guide.

SQLite chose the slow plan here, because it had no figures on how the values are spread. In PostgreSQL, `ANALYZE` collects them. SQLite has `ANALYZE` too, but it only records the spread if it was built with an option called `STAT4`. The one used here wasn't, so the plan stays the same. Out-of-date statistics are a common reason for a query that was fast yesterday.

## What an index costs

Every insert, and every update of an indexed column, must update each index too. Inserting 200,000 rows took 0.17 seconds with no index, 0.45 with one and 1.6 with five. Tables that take a stream of fills or quotes should have few.

## More than one query

Some slowness isn't in any single query. **N+1 queries** means running one query for a list of 500 orders, then one more for each order's fills. Each is fast, but 501 round trips at 0.5 ms take a quarter of a second. Fetch the fills with one join, or with `WHERE order_id IN (...)`.

Similarly, inserting rows one at a time, each in its own transaction, waits for the disk each time. Put a thousand in one transaction.

## Common mistakes

- **Adding an index without reading the plan** before and after.
- **Putting the range column first.**
- **Wrapping the indexed column in a function.**
- **Testing on a small table,** where a scan is always fast.
- **One index for each column,** instead of one that matches the query.

## In an interview

For "this query is slow", go in order:

1. How slow, how often, and since when?
2. Look at the plan. Is it scanning, sorting, or misjudging the number of rows?
3. Can the query be rewritten so that an existing index works?
4. If not, which index would, and what will it cost the writes?
5. If it really has to read most of the table, is this the right place? A summary table or a column store may be better.

"Equality first, then the range, then the columns it needs to cover" is worth being able to say without thinking.
