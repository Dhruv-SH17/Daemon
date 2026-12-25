## Approach

Number every share bought in a symbol, in order: 0, 1, 2 and so on. The first buy of 100 is shares 0 to 99, and the next is 100 to 199. Number the shares sold in the same way.

FIFO means that the share sold as number *k* is the share bought as number *k*. So a sell closes a buy exactly where their ranges overlap:

```
bought  |---- 1: 0 to 100 ----|---- 2: 100 to 200 ----|
sold    |---------- 3: 0 to 150 ----------|
```

- Two ranges, each including its start but not its end, overlap when each starts before the other ends.
- The overlap runs from the later start to the earlier end.

The running total gives the ends. In SQLite, `min` and `max` with two arguments work on one row. Other databases call these `least` and `greatest`.

## Why no check on time is needed

The join never says that the buy came before the sell. It doesn't have to: total sales never exceed total purchases at any point, so share *k* is always bought before it's sold.

## Complexity

The number of matches is at most the number of fills, since each match finishes a buy or a sell. But SQLite compares every sell with every buy of the same symbol to find them, so the join is O(B × S) for each symbol. For very active symbols, a loop with a queue is O(n) and the better choice. Say so in an interview.

## Follow-up questions

- **How do you get the shares still held?** Compare each buy's range with the total sold: `end_share - max(first_share, total_sold)`, where it's above 0.
- **What about last in, first out?** This trick doesn't work, because a later buy goes on top. The share a sell closes depends on the order in which buys and sells mix. Use a loop with a stack.
- **What about short positions?** Then a buy can close an earlier sell. Match share *k* bought with share *k* sold as before, but work out the sign from which came first.
