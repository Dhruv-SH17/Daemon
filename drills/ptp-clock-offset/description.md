## Task

A slave clock learns its error by exchanging messages with a master clock:

```
master  t1 ----- Sync ------>  t2  slave
master  t4 <-- Delay_Req ----  t3  slave
```

`t1` and `t4` are read from the master's clock, `t2` and `t3` from the slave's.

```cpp
struct Exchange { std::int64_t t1, t2, t3, t4; };  // nanoseconds

std::int64_t path_delay_ns(const Exchange& e);
std::int64_t offset_ns(const Exchange& e, std::int64_t asymmetry_ns = 0);
std::int64_t best_offset_ns(std::span<const Exchange> exchanges);
```

## Requirements

- The **offset** is the slave's clock minus the master's. If it's positive, the slave is ahead.
- `path_delay_ns` returns the average of the two one-way delays.
- `offset_ns` assumes both directions take the same time, except that the path from master to slave takes `asymmetry_ns` longer than the path back. This may be negative.
- `best_offset_ns` returns the offset, with no asymmetry, of the exchange with the smallest path delay. If several share it, use the earliest. The span isn't empty.
- Divide by 2 last, with ordinary integer division. Timestamps are nanoseconds since 1970, so they're about 1.8 * 10^18. Don't use floating point.

## Example

The slave is 1000 ns ahead, and each direction takes 300 ns:

```
t1 = 0    t2 = 1300    t3 = 5000    t4 = 4300
offset = ((1300 - 0) - (4300 - 5000)) / 2 = 1000
delay  = ((1300 - 0) + (4300 - 5000)) / 2 = 300
```
