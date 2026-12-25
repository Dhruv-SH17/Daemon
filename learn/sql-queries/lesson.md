Orders, positions and reference data usually live in a relational database, and somebody has to get answers out of it. SQL rounds are common for bank and data-heavy roles. They're quick to prepare for, because the same few ideas come up again and again.

The exercises here use **SQLite 3.46**. Nearly everything carries over to PostgreSQL and other databases, and the lessons say where it doesn't.

## Tables and questions

A **table** is a set of rows with the same columns. The rows have **no order** unless you ask for one. A query describes the result you want, not the steps to get it. The database chooses those.

```sql
SELECT symbol, price, size
FROM trades
WHERE size >= 500
ORDER BY price DESC;
```

## The order it runs in

You write `SELECT` first, but it runs almost last. This order explains most error messages:

| Step | Clause | What it does |
|---|---|---|
| 1 | `FROM`, `JOIN` | Builds the rows |
| 2 | `WHERE` | Drops rows |
| 3 | `GROUP BY` | Gathers rows into groups |
| 4 | `HAVING` | Drops groups |
| 5 | `SELECT` | Works out the columns, including window functions |
| 6 | `DISTINCT`, `ORDER BY` | Removes duplicates, then sorts |
| 7 | `LIMIT` | Keeps the first few |

So `WHERE` can't use `sum(size)`, because there are no groups yet. In standard SQL it can't use a name you give in `SELECT` either. `ORDER BY` can.

This is the logical order. The database may do the work differently, as long as the answer is the same.

## Grouping

`GROUP BY symbol` turns all the rows with the same symbol into one row. Every other column then needs an **aggregate**, such as `sum`, `count`, `avg`, `min` or `max`, to turn many values into one.

```sql
SELECT symbol, count(*) AS trades, 1.0 * sum(price * size) / sum(size) AS vwap
FROM trades
WHERE traded_on = '2026-01-05'     -- picks rows
GROUP BY symbol
HAVING count(*) >= 10;             -- picks groups
```

What about a column that's neither grouped nor aggregated? PostgreSQL gives an error, unless it's fixed by the primary key you grouped by. SQLite **picks a value from any row** and says nothing. Treat that as a bug.

With no `GROUP BY`, an aggregate treats the whole table as one group and always returns one row, even if the table is empty. In that case `count(*)` is 0, but `sum(size)` is NULL. Use `coalesce(sum(size), 0)` if you want 0. `coalesce` returns its first argument that isn't NULL.

To count some of the rows in a group, put a `CASE` inside the aggregate:

```sql
sum(CASE WHEN side = 'B' THEN size ELSE 0 END) AS bought
```

## NULL means unknown

NULL isn't zero or an empty string. It means "there's no value here". Comparing it with anything gives NULL, even with itself:

| Expression | Result |
|---|---|
| `NULL = NULL` | NULL |
| `NULL <> 'ACME'` | NULL |
| `5 > NULL` | NULL |
| `NULL IS NULL` | true |
| `1 NOT IN (2, NULL)` | NULL |

`WHERE` keeps a row only if its test is **true**, so NULL counts as a no. This leads to the most common wrong answers:

- `WHERE client <> 'ACME'` drops rows with no client. Use `client IS DISTINCT FROM 'ACME'`, or add `OR client IS NULL`.
- `WHERE x NOT IN (SELECT y ...)` returns **nothing at all** if any `y` is NULL. Use `NOT EXISTS`, which the [next lesson](/learn/sql-joins) covers.
- `count(column)` skips NULLs, and `count(*)` doesn't. `avg` skips them too.

## Numbers and dates

- **Integer division** drops the fraction: `7 / 2` is 3. Write `1.0 * a / b`. MySQL and Oracle give 3.5.
- **Money** shouldn't be stored as floating point. Use integers of the smallest unit, or `NUMERIC` in databases that have it.
- **Time ranges** should include the start and exclude the end: `ts >= '2026-01-05' AND ts < '2026-01-06'`. `BETWEEN` includes both ends, so it either misses the last day or counts midnight twice.
- SQLite has no date type. Text such as `2026-01-05 09:30:00` works well, because it sorts in time order.

## Naming the steps

A **common table expression**, or CTE, gives a name to a query so that the next one can use it:

```sql
WITH daily AS (
    SELECT symbol, traded_on, sum(size) AS volume
    FROM trades
    GROUP BY symbol, traded_on
)
SELECT symbol, avg(volume) AS average_volume
FROM daily
GROUP BY symbol;
```

Averaging a sum needs two levels, and CTEs let you read them from top to bottom. For each one, say what a single row stands for: "one row for each symbol and day". If you can't say it, the query is probably wrong.

## Common mistakes

- **Filtering a group in `WHERE`,** or a row in `HAVING`.
- **Forgetting that a column can be NULL.**
- **Averaging averages.** The mean of each day's VWAP isn't the VWAP of the week. Add up the parts, then divide.
- **Relying on the order of rows** without `ORDER BY`. It can change after an index is added.
- **`SELECT *` in code.** A new column can break it, and it reads more than you need.

## In an interview

Ask before you write: which columns can be NULL, what makes a row unique, and what should happen with ties and empty groups. Then say your plan one level at a time: "First, one row for each order with its filled quantity. Then I group those by desk." Finish by checking your query against a small example, including a row that should be left out.
