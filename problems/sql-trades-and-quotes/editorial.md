## Approach

For one trade, the quote is easy: search the index for the symbol, start at the trade's time, step back and stop at the first row. A **correlated subquery** does this for each trade.

The index on `(symbol, ts)` makes it fast. SQLite adds the primary key to the end of every index entry, so the index is really sorted by `(symbol, ts, quote_id)`. Reading it backwards gives exactly the order that the subquery asks for, so there's no sort, and `LIMIT 1` stops after one entry.

The subquery returns only the id. The join then fetches the row, and being a left join, keeps trades with no quote.

## Why the obvious query is slow

```sql
FROM trades AS t
LEFT JOIN quotes AS q ON q.symbol = t.symbol AND q.ts <= t.ts
-- then row_number() ... ORDER BY q.ts DESC, and keep 1
```

This is right, but joins each trade to **every** earlier quote. With 20,000 trades and 40,000 quotes for each symbol, that's hundreds of millions of rows made only to be thrown away.

Since a quote older than 5 seconds doesn't count, adding `AND q.ts >= t.ts - 5000` to that join limits the rows. It can be quick enough if quotes are sparse, but not for a busy symbol.

## Complexity

O(T log Q) for T trades and Q quotes.

## Follow-up questions

- **Another way?** Put both tables in one list with `UNION ALL`, sort by symbol and time, and carry the last quote forward with a window function. It sorts everything once, which suits a column store that has no index to search.
- **When is `<=` wrong?** If a trade and a quote share a time, you may not know which came first. A quote with the same timestamp can be the *result* of the trade. Many studies use the quote from strictly before it, or a little earlier.
- **Whose clock?** If trades and quotes are stamped by different machines, the clocks may differ by more than the gap between quotes.
