Think of the index as a list sorted by its first column, then its second, and so on.

- `(symbol, ts, ...)`: all of one symbol's rows are together, in time order. The query reads one unbroken stretch, and no sort is needed.
- `(ts, symbol, ...)`: the time range is one stretch, but it holds every symbol's trades. The query has to read them all and throw most away.
- `(symbol, ts)` finds the right rows, but then looks each one up in the table to get its price. That's a separate search for every row. Adding `price` at the end avoids it.

A covering index costs space, and makes every insert slower. It's worth it for a query that runs constantly and reads many rows, but not for every query.

PostgreSQL can write this as `ON trades (symbol, ts) INCLUDE (price)`, which stores the price without sorting by it.

**Say it aloud:** "Equality columns first, then the range, then whatever makes it covering."
