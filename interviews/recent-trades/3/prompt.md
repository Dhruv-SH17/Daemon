The volume has gone up ten times, and one instance runs for each of 5,000 instruments. The queues now take gigabytes, and the allocations show up as spikes in latency. The strategy can accept a window that moves **in steps** instead of trade by trade.

The constructor changes, and nothing else does:

```cpp
RecentTrades(std::int64_t window, std::int64_t buckets);
```

- Time is cut into buckets of `window / buckets` milliseconds, starting at 0. `window` is a multiple of `buckets`, and both are more than 0. A trade at `time` is in bucket number `time / (window / buckets)`.
- At `now`, the window is the bucket that `now` is in, and the `buckets - 1` before it.
- **No call may allocate** after the constructor, and memory must not depend on the number of trades.
- The work in each call may depend on `buckets`, which is about 60, but not on the number of trades.

```cpp
RecentTrades t(1000, 10);   // buckets of 100 ms
t.add(150, 100, 1);         // bucket 1
t.vwap(1099);               // 100: buckets 1 to 10
t.vwap(1100);               // nullopt: buckets 2 to 11
```
