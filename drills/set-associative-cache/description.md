## Task

Simulate one level of a real cache: several ways per set, least recently used (LRU) replacement, and write-back.

```cpp
class Cache {
public:
    struct Result { bool hit; bool writeback; };

    Cache(std::size_t size, std::size_t ways, std::size_t line);  // in bytes, except ways
    Result access(std::uint64_t addr, bool write);
    std::size_t hits() const;
    std::size_t misses() const;
};
```

## Requirements

- The number of sets is `size / (ways * line)`. It and `line` are powers of two. The cache starts empty.
- A line can be in any way of its set. On a miss, load it into an empty way if there is one. Otherwise, replace the line in that set that was used least recently. Hits and misses both count as a use.
- A write marks its line as dirty. A write that misses loads the line first, then marks it (this is called write-allocate).
- `writeback` is `true` if this access evicted a dirty line. A write to a line that stays in the cache isn't a write-back.
- An access takes time proportional to `ways`, not to the size of the cache.

## Example

One set of two 64-byte lines:

```cpp
Cache c(128, 2, 64);
c.access(0, true);     // miss
c.access(64, false);   // miss, the set is now full
c.access(0, false);    // hit, so line 64 is now the oldest
c.access(128, false);  // miss, evicts line 64, which is clean
c.access(64, false);   // miss, evicts line 0, which is dirty: writeback
```
