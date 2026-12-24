## Prerequisites

**What you should already know**

- Big-O notation, especially what O(1) on average means
- How to use iterators
- What "least recently used" means as a rule for eviction

**What to study first**

- [`std::unordered_map`](https://en.cppreference.com/w/cpp/container/unordered_map) and [`std::list`](https://en.cppreference.com/w/cpp/container/list): what each does quickly
- [Iterator invalidation](https://en.cppreference.com/w/cpp/container#Iterator_invalidation) for each container
- [Cache replacement policies](https://en.wikipedia.org/wiki/Cache_replacement_policies), for background

## Task

A gateway needs reference data (tick size, lot size, currency) for each instrument it trades. The full set lives in a slow database, so you keep the most recently used instruments in memory. Implement that cache.

```cpp
template <class Key, class Value>
class LruCache {
public:
    explicit LruCache(std::size_t capacity);

    const Value* get(const Key& key);
    const Value* peek(const Key& key) const;
    std::optional<Key> put(const Key& key, Value value);
    bool erase(const Key& key);
    std::size_t size() const;
};
```

## Requirements

"Refresh" means making an entry the most recently used one.

| Operation | Key present | Key absent |
|---|---|---|
| `get` | returns a pointer to the value, **refreshes** | returns `nullptr` |
| `peek` | returns a pointer to the value, doesn't refresh | returns `nullptr` |
| `put` | overwrites the value, **refreshes**, returns `nullopt` | inserts as the most recently used entry |
| `erase` | removes the entry, returns `true` | returns `false` |

- If `put` inserts into a full cache, it first evicts the least recently used entry and returns that entry's key. Otherwise it returns `nullopt`. Overwriting never evicts.
- A lookup or `erase` that finds nothing changes nothing.
- Every operation is O(1) on average.
- `get`, `peek` and a `put` that overwrites don't allocate memory (beyond what `Key` and `Value` do themselves).
- A returned pointer stays valid until that entry is evicted or erased. Overwriting updates the value in place, so the pointer then sees the new value.
- An evicted, erased or overwritten value is destroyed before the call returns.
- The cache isn't copyable.

## Constraints

- `capacity` is at least 1.
- `Key` is copyable, and works with `std::hash` and `==`.
- `Value` may be move-only. It is move-constructible and move-assignable.
- Single-threaded. You don't need to handle exceptions thrown by `Key` or `Value`.

## Example

```cpp
LruCache<std::string, int> ticks(2);
ticks.put("VOD.L", 1);
ticks.put("BP.L", 2);
ticks.get("VOD.L");      // VOD.L is now the most recent
ticks.put("AZN.L", 3);   // returns "BP.L"
ticks.get("BP.L");       // nullptr
```

## Why this matters

This is a standard interview question because it tests whether you can combine two containers and keep them consistent. In C++ it also tests iterator and pointer validity: which operations invalidate what, and what happens if someone copies the object?
