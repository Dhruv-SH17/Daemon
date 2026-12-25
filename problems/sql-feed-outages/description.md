## Prerequisites

- `lag` and running totals: [window functions](/learn/sql-window-functions)

## Task

Each market data feed sends a heartbeat every few seconds while it's connected. Group the heartbeats into sessions, and show how long the feed was down before each.

```sql
CREATE TABLE heartbeats (feed TEXT NOT NULL, ts INTEGER NOT NULL);   -- ts is in seconds
```

## Requirements

- A heartbeat **more than 10 seconds** after the feed's previous one starts a new session. So does a feed's first heartbeat. One exactly 10 seconds later doesn't.
- Return one row for each session:

| Column | Contents |
|---|---|
| `feed` | |
| `session` | 1 for the feed's first session, then 2, 3 and so on |
| `started` | Time of its first heartbeat |
| `ended` | Time of its last heartbeat |
| `beats` | How many heartbeats it has |
| `down_before` | Seconds since the last heartbeat of the session before, or NULL for the first session |

- Sort by `feed`, then `session`.
- The table has no key, so the same heartbeat can appear twice. Each copy counts in `beats`.

## Constraints

- SQLite 3.46, in one query.
- There can be 200,000 heartbeats, so don't compare every pair.

## Example

Feed `A` has heartbeats at 100, 105, 115, 126 and 130.

| feed | session | started | ended | beats | down_before |
|---|---|---|---|---|---|
| A | 1 | 100 | 115 | 3 | NULL |
| A | 2 | 126 | 130 | 2 | 11 |

## Why this matters

Finding unbroken runs in a list of events is called **gaps and islands**. The same query finds trading sessions, user visits, outages and periods when a position was open. Interviewers like it because it can't be done with `GROUP BY` alone, and the trick is short enough to explain at a whiteboard.
