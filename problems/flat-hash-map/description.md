## Prerequisites

**What you should already know**

- How a hash table works, including collisions and load factor
- How to use `std::unordered_map`
- Why data that sits together in memory is faster to read

**What to study first**

- [Open addressing](https://en.wikipedia.org/wiki/Open_addressing) and [linear probing](https://en.wikipedia.org/wiki/Linear_probing). The second page describes deletion, so skip that part if you'd like to work it out yourself
- Why `std::unordered_map` is slow: most implementations allocate a node for each element
- In Daemon: problem 6, Bit Toolkit and Price Level Bitmap

## Task

An order book must find an order by its id on every cancel and every fill. Write a hash map from `std::uint64_t` id to value that keeps all its entries in one array.

```cpp
template <class V, class Hash = IdHash>
class OrderMap {
public:
    explicit OrderMap(std::size_t expected = 0);

    bool insert(std::uint64_t id, V value);  // false if already present
    V* find(std::uint64_t id);               // nullptr if absent
    const V* find(std::uint64_t id) const;
    bool erase(std::uint64_t id);            // false if absent

    std::size_t size() const;
    std::size_t capacity() const;            // number of slots
};
```

## Requirements

**Layout**

- Use open addressing: entries live in the slots themselves, not in separately allocated nodes. Use linear probing: if a slot is taken, try the next one, and go from the last slot to the first.
- The capacity is always a power of two, and at least 8. An id's home slot, where probing starts, is `Hash{}(id) & (capacity - 1)`. `IdHash` is provided in the starter.

**Growth**

- The map is never more than half full: `size() <= capacity() / 2`.
- The constructor picks the smallest capacity that can hold `expected` entries.
- The capacity doubles only when an insert of a new id would break the limit. It never shrinks.

**Operations**

- `insert` of an id that is already present returns `false` and changes nothing.
- Every 64-bit id is valid, including 0 and the maximum.
- `erase` uses **backward-shift deletion**. Move later entries of the run back to close the gap, so the map looks as if the erased entry had never been there. Don't leave tombstones, which are markers for deleted entries.
- `erase` destroys the erased value before it returns.
- If the capacity doesn't change, no operation allocates memory (beyond what `V` does itself).
- Pointers returned by `find` are valid until the next insert or erase.

**Speed**

- With 300,000 live orders and a steady mix of `find`, `erase` and `insert`, it must be at least 1.25 times as fast as `std::unordered_map`.

## Constraints

- `V` is default-constructible and movable, but may be move-only.
- Single-threaded. You don't need to handle exceptions thrown by `V`.

## Example

```cpp
OrderMap<int> m;     // capacity 8
m.insert(1001, 50);  // true
m.insert(1001, 99);  // false: the value is still 50
*m.find(1001) -= 20; // 30 left
m.erase(1001);       // true
m.find(1001);        // nullptr
```

## Why this matters

`std::unordered_map` normally allocates a node per entry, so each lookup follows pointers to memory that may not be in the cache, and each new order calls the allocator. A flat table usually finds its entry within one or two cache lines.

Deletion is the interesting part. Over a trading day, far more orders pass through the map than are ever live at once. Tombstones would pile up and make probes longer, until a rebuild causes a latency spike at an unpredictable time.
