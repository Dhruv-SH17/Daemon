`GROUP BY` turns many rows into one. Often you want to keep the rows, and add something about the others: a rank, a running position, the previous price. Window functions do that. They're the main topic of harder SQL interviews, because most questions about time or ranking need one.

## The idea

```sql
SELECT trade_id, symbol, size,
       sum(size) OVER (PARTITION BY symbol) AS symbol_volume
FROM trades;
```

Every trade stays, and each gets its symbol's total beside it. `OVER` makes it a window function. Inside the brackets there are up to three parts:

- `PARTITION BY` splits the rows into separate groups. Without it, all rows are one group.
- `ORDER BY` puts each group in order. It's separate from the query's own `ORDER BY`.
- The **frame** says which rows around the current one to use.

## Numbering rows

For prices 5, 5, 3, highest first:

| Function | Gives |
|---|---|
| `row_number()` | 1, 2, 3 |
| `rank()` | 1, 1, 3 |
| `dense_rank()` | 1, 1, 2 |

The most useful pattern in SQL is **one row from each group**, such as the latest quote for each symbol:

```sql
WITH numbered AS (
    SELECT *, row_number() OVER (PARTITION BY symbol ORDER BY ts DESC, quote_id DESC) AS n
    FROM quotes
)
SELECT * FROM numbered WHERE n = 1;
```

The CTE is needed because window functions run in the `SELECT` step, after `WHERE`. Add a unique column to the end of the `ORDER BY`. Otherwise ties are settled any way the database likes, and the answer can change between runs.

## Looking at neighbours

`lag(x)` is the value from the previous row, and `lead(x)` from the next. At the edge they give NULL.

```sql
SELECT symbol, day, close,
       1.0 * close / lag(close) OVER (PARTITION BY symbol ORDER BY day) - 1 AS ret
FROM closes;
```

Without the `PARTITION BY`, the first day of one symbol would be compared with the last day of another.

`lag` counts rows, not days. That's right for returns, which should skip weekends. It's wrong if you mean "exactly one day ago" and days can be missing.

## Running totals and frames

With an `ORDER BY`, an aggregate becomes a running one:

```sql
sum(qty) OVER (PARTITION BY symbol ORDER BY ts)
```

The default frame is `RANGE BETWEEN UNBOUNDED PRECEDING AND CURRENT ROW`. `RANGE` treats **rows with equal values as one step**. Here `k` has a tie:

| k | v | `sum(v) OVER (ORDER BY k)` | ... with `ROWS UNBOUNDED PRECEDING` |
|---|---|---|---|
| 1 | 10 | 10 | 10 |
| 2 | 20 | 60 | 30 |
| 2 | 30 | 60 | 60 |
| 3 | 40 | 100 | 100 |

If each row needs its own total, make the order unique, and say `ROWS` to be clear.

A moving average names both ends of its frame:

```sql
avg(price) OVER (ORDER BY ts, trade_id ROWS BETWEEN 19 PRECEDING AND CURRENT ROW)
```

The first 19 rows average whatever there is so far. If that isn't wanted, count the rows in the frame and return NULL when there are too few.

**The `last_value` trap.** The default frame ends at the current row, so `last_value(price)` returns the current row's price. Use `first_value` with the order reversed.

## Gaps and islands

Questions about **unbroken runs** all have the same three steps. Take "group heartbeats into sessions, where a silence of over 10 seconds starts a new one":

1. Use `lag` to mark each row that starts a run with a 1, and the rest with a 0.
2. Take a running total of the marks. Every row in a run now has the same number.
3. Group by that number.

```
ts      100  105  115  126  130
start     1    0    0    1    0
run       1    1    1    2    2
```

The same trick carries a value forward over missing rows. A running `count(price)` goes up only where there's a price, so each price shares a number with the empty rows after it.

## What it costs

A window function sorts the rows by its partition and order, so it costs O(n log n), then one pass. An index in the same order can save the sort. Several functions with the same `OVER` share the work, and you can name it once:

```sql
SELECT min(price) OVER w, max(price) OVER w FROM trades
WINDOW w AS (PARTITION BY symbol ORDER BY ts, trade_id);
```

The alternative is a subquery that runs again for every row, which is O(n²) without an index.

## Common mistakes

- **Using a window function in `WHERE`.** Name it in a CTE, and filter outside.
- **Filtering too early.** `WHERE day = '2026-01-05'` leaves `lag` nothing to look back at.
- **An order with ties** in a running total or `row_number`.
- **Forgetting `PARTITION BY`,** which mixes symbols together.
- **A centred moving average in research.** Rows that follow the current one are the future.

## In an interview

Recognise the words. "Top N in each", "latest for each", "compared with the previous", "cumulative" and "consecutive" all mean a window function. Before writing it, say: "I partition by symbol, order by time, and break ties by id." If ties matter, ask whether tied rows should share a rank.
