## Approach

1. **Mark the starts.** Compare each heartbeat with the one before it. A start is a 1, and anything else is a 0.
2. **Add up the marks.** A running total goes up by 1 at each start and stays level in between, so every row in a session gets the same number.
3. **Group by that number.** What's left is `min`, `max` and `count`.

For the example:

```
ts        100  105  115  126  130
start       1    0    0    1    0
session     1    1    1    2    2
```

`down_before` uses `lag` again, this time over whole sessions.

## The details

- **Two CTEs are needed**, because one window function can't be used inside another.
- **Duplicates are harmless.** The gap between two copies is 0, so the second never starts a session. The default window frame treats both copies as one step, which gives both the same total.
- **`previous IS NULL`** is needed, because `ts - NULL > 10` isn't true. Without it, the first session would be number 0.

## Complexity

O(n log n) for the sort. With an index on `(feed, ts)`, SQLite can read the rows in order instead.

## The other islands trick

For runs of **consecutive** numbers, subtract the row's position from its value. The result is constant within a run:

```
seq                 5  6  7  10  11
row_number          1  2  3   4   5
seq - row_number    4  4  4   6   6
```

It's shorter, but it only works when the step is fixed.

## Follow-up questions

- **How would you find feeds that are down now?** Take each feed's latest heartbeat and compare it with the current time. This query can't show it, because an outage only appears once it's over.
- **What about doing it live?** Keep the last time for each feed in memory. When a heartbeat arrives more than 10 seconds later, close one session and open the next.
