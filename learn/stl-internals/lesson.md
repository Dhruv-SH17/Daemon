Choosing a container by its big-O alone leads to slow code, and holding an iterator too long leads to crashes. Both make sense once you know the memory layout.

## `vector`

A `std::vector` is three pointers (24 bytes): the start, the end of the elements, and the end of the capacity. The elements are contiguous, so a scan suits the cache and the prefetcher.

When it's full, `push_back` allocates a bigger array, moves the elements and frees the old array. libstdc++ doubles the capacity. Because it grows by a **factor**, n pushes copy O(n) elements in total, so each push is O(1) **amortised**. One unlucky push still pays for everything, so on a hot path `reserve` in advance.

**The reserve trap:** `v.reserve(v.size() + batch)` before every batch asks for exactly that much. In libstdc++ you then reallocate every time, and the total cost becomes quadratic.

## Invalidation

A pointer, reference or iterator is **invalidated** when the element moves or dies. Using it afterwards is undefined behaviour.

| Container | Insert | Erase |
|---|---|---|
| `vector` | Everything, if it reallocates. Otherwise, from the insertion point on | From the erased element on |
| `deque` | At the ends: iterators, but not references. In the middle: everything | At the ends: only the erased element. In the middle: everything |
| `list`, `map`, `set` | Nothing | Only the erased element |
| `unordered_map` | Iterators, if it rehashes. References survive | Only the erased element |

The classic bug is erasing in a loop. `erase` returns the next valid iterator:

```cpp
for (auto it = m.begin(); it != m.end();)
    it = expired(*it) ? m.erase(it) : std::next(it);
```

For a vector that loop is correct, but O(n²), because each erase shifts the tail. Use `std::erase_if(v, pred)`, or the older `v.erase(std::remove_if(...), v.end())`. `remove_if` alone doesn't change the size.

## `map` and `list`

Each element is a separate heap **node**. A `std::map<int, int>` node is 40 bytes in libstdc++, for 8 bytes of data. Looking up one of a million keys follows about 20 pointers, and many are cache misses at up to 100 ns each. For small or rarely changed data, a sorted vector is usually faster, despite O(n) inserts.

You get stable addresses in return. That's why an [LRU cache](/problems/lru-cache) pairs a list with a hash map.

## `unordered_map`

The standard promises that references survive a rehash. In practice that forces one node per element, linked into buckets. So each insert allocates, and each lookup follows the bucket pointer and then a node. When the **load factor** (elements per bucket) would pass 1.0, it rehashes everything, which is a latency spike. Call `reserve` first.

A **flat** hash map stores elements in one array and probes neighbouring slots. It's usually faster, but loses the stable addresses.

**Hashing.** libstdc++ hashes an integer to itself. If you combine two fields with XOR, `(1, 2)` and `(2, 1)` collide, and equal fields give 0. Pack or mix the fields instead.

**String keys.** `find` takes a `const std::string&`, so passing a `string_view` won't compile, and passing a literal builds a temporary. Since C++20, a **transparent** hash and equality (each with an `is_transparent` member type) let `find` take a `string_view` directly.

## `string`

libstdc++'s `std::string` is 32 bytes and stores up to 15 characters inside itself. This is the **small string optimisation**. Moving a short string copies its characters, so a `string_view` of the old string doesn't follow the text to the new one.

## `deque`

A deque is an array of pointers to fixed-size blocks. It grows at both ends without moving elements, so references survive. Even an empty one allocates in libstdc++.

## Common mistakes

- **Keeping a reference across `push_back`.** This includes a `const T&` parameter of your own function, if the caller passed an element of the vector it pushes to. `v.push_back(v[0])` itself is safe.
- **`operator[]` on a map to test for a key.** It inserts one. Use `find` or `contains`.
- **Choosing `list` for fast inserts** when finding the position is what costs.

## In an interview

State the layout first, then derive the costs. When you hold a pointer into a container, say what keeps it valid.

Worth saying: "Both lookups are O(1), but `unordered_map` chases a pointer to a node, so I'd expect a flat table to win unless I need stable addresses."
