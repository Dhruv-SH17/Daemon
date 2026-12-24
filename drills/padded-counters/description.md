## Task

Several threads count events. If they share one atomic counter, its cache line bounces between cores. Give each thread its own shard, and add the shards up when someone asks for the total.

```cpp
template <std::size_t Shards>
class ShardedCounter {
public:
    void add(std::size_t shard, std::uint64_t n);
    std::uint64_t total() const;
    const void* address(std::size_t shard) const;  // where that shard's count is stored
};
```

## Requirements

- Assume 64-byte cache lines. No two shards share a line, and no shard shares a line with anything outside the `ShardedCounter`.
- `add` is called with a valid shard. Any thread may call any function at any time, and no update may be lost.
- `total` may miss updates that are still in progress. Once the writers have been joined, it's exact.
- Use relaxed ordering, since no other data is published through the counts.

## Example

```cpp
ShardedCounter<4> c;
c.add(0, 5);
c.add(3, 2);
c.total();  // 7
```
