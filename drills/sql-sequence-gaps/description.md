## Task

A feed handler stores the sequence number of every message it receives. Find the ranges that never arrived.

```sql
CREATE TABLE messages (channel INTEGER NOT NULL, seq INTEGER NOT NULL, PRIMARY KEY (channel, seq));
```

## Requirements

- Return the columns `channel`, `first_missing` and `last_missing`, with one row for each unbroken range of missing numbers.
- Sort by `channel`, then `first_missing`.
- Only look between the lowest and highest number that arrived on each channel.
- A channel can have millions of numbers missing in one range, so don't generate every number.

## Example

Channel 1 received 5, 6, 9, 10 and 12. The result is `1, 7, 8` and `1, 11, 11`.
