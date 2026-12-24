## Prerequisites

**What you should already know**

- How to use `std::map` and `std::string_view`
- What a checksum is for
- That the operating system keeps written data in memory for a while before it reaches the disk

**What to study first**

- [Databases and storage](/learn/databases-and-storage), especially write-ahead logging
- [File systems and buffering](/learn/file-systems-and-buffering), for what `fsync` promises
- The [Write-Ahead Log](/drills/wal-recovery) drill, which covers the format of one record

## Task

Write a key-value store that keeps its data in memory and survives a crash. It records each change in a log before applying it, and can replace a long log with a snapshot.

```cpp
struct WriteBatch {
    void put(std::string key, std::string value);
    void erase(std::string key);
};

template <class Storage>
class KvStore {
public:
    explicit KvStore(Storage& storage);   // recovers whatever is there
    std::optional<std::string> get(const std::string& key) const;
    std::size_t size() const;             // number of keys

    void put(const std::string& key, const std::string& value);
    void erase(const std::string& key);
    void commit(const WriteBatch& batch); // all of it or none of it
    void checkpoint();
};
```

The tests supply `Storage`, which stands for two files on a disk:

```cpp
std::string read_log();
void append_log(std::string_view bytes);        // stays in the OS cache until sync_log
void sync_log();                                // everything appended so far is now safe
void truncate_log(std::size_t size);            // cuts the log, durably

std::string read_snapshot();                    // empty if there has never been one
void replace_snapshot(std::string_view bytes);  // durable, and never leaves half a file
```

In a crash, bytes that were appended but not synced may be lost. The log can keep all of them, none, or **any part from the front**, and what's kept may be damaged.

## Requirements

**Writing**

- When `put`, `erase` or `commit` returns, the change survives a crash. If a crash comes first, recovery finds either the whole change or none of it.
- Operations in a batch apply in order, so a later one for the same key wins. Erasing a key that doesn't exist is allowed.
- Each `put`, `erase` or `commit` makes **exactly one** `append_log` call and one `sync_log` call, however large the batch is. An empty batch may do nothing at all.
- If `append_log` or `sync_log` throws, let the exception through. The change must not be visible to `get`. From then on, every call to `put`, `erase`, `commit` and `checkpoint` throws `std::runtime_error` and doesn't touch the storage. `get` still works.

**Recovering**

- The constructor restores the snapshot, then every intact change in the log, in order. It stops at the first record that's incomplete or damaged and ignores the rest.
- It then cuts off whatever it ignored, so that later changes can be recovered. If there's nothing to cut, it doesn't write to the storage.
- If the snapshot isn't empty and is damaged, throw `std::runtime_error`. Don't start with missing data.
- Any single changed byte, in either file, must be noticed.

**Checkpoints**

- `checkpoint` saves the whole state as a snapshot and empties the log. A crash at any point in it loses nothing.
- If the storage throws during a checkpoint, treat it like a failed write.

You choose both formats.

## Constraints

- Keys and values can be empty and can hold any bytes. Each file stays below 4 GiB.
- One thread uses the store. The storage outlives it.
- A checksum that misses damage once in 4 billion times is good enough.

## Example

```cpp
Storage disk;
{
    KvStore store(disk);
    store.put("AAPL", "100");
    WriteBatch b;
    b.put("MSFT", "50");
    b.erase("AAPL");
    store.commit(b);
}                             // the process dies here
KvStore store(disk);
store.get("MSFT");            // "50"
store.get("AAPL");            // nothing
```

## Why this matters

Order gateways, matching engines and databases all have to answer the same question: after a crash, what do we know for certain? The answer nearly always starts with a log. Getting the order of the steps right is most of the work, and it's easy to get wrong in ways that only a crash reveals.
