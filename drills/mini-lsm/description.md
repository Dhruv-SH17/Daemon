## Task

A **log-structured merge tree** (LSM tree) turns random writes into sequential ones. Writes go to a small sorted table in memory. When that fills up, it's saved as a sorted **run** that never changes again. Write a version that keeps its runs in memory.

```cpp
class MiniLsm {
public:
    explicit MiniLsm(std::size_t memtable_limit);
    void put(const std::string& key, const std::string& value);
    void erase(const std::string& key);
    std::optional<std::string> get(const std::string& key) const;
    void compact();

    std::size_t run_count() const;
    std::size_t run_entries() const;   // entries in all the runs, including tombstones
};
```

## Requirements

- `get` returns the newest value, or nothing if the key was never written or has been erased.
- `erase` always records a **tombstone**, an entry that says "deleted", even if the key doesn't exist.
- Writing a key that's already in the memory table replaces its entry. As soon as the memory table holds `memtable_limit` different keys, counting tombstones, it becomes a new run and the memory table is emptied.
- `compact` merges all the runs into one that keeps only the newest entry for each key, then drops the tombstones. If nothing is left, there are no runs. The memory table isn't touched.
- `get` takes O(log n) time in each run. Runs are stored as sorted arrays, not as maps.

## Example

```cpp
MiniLsm db(2);
db.put("a", "1");
db.put("b", "2");      // the memory table is full, so this makes run 1
db.put("a", "3");
db.erase("b");         // run 2
db.get("a");           // "3"
db.get("b");           // nothing
db.compact();          // one run, with one entry
```
