## Approach

Use two containers:

- A doubly linked list of `(key, value)` pairs, most recent first. It gives O(1) removal from the middle and from the back.
- A hash map from key to list iterator. It gives O(1) lookup.

The list node stores the key as well as the value, because eviction starts from the back of the list and must find the matching map entry.

To refresh an entry, use `std::list::splice`. It relinks the existing node at the front, so it allocates nothing and every iterator and pointer stays valid. Erasing the node and pushing a new one also gives the right order, but it calls the allocator twice on every hit, and it breaks pointers that callers hold.

## Details that catch people out

- **Overwriting in a full cache.** Check for the key before checking the size, or you evict an entry for no reason.
- **Copying.** The compiler-generated copy duplicates the map, but its iterators still point into the *original* object's list. Delete the copy operations, or rebuild the map.
- **Eviction order.** Copy the key out before you pop the node that owns it.

## Complexity

Every operation is O(1) on average, and O(n) in the worst case if all keys collide. Each entry costs two heap nodes, so a hit follows at least two pointers and may take several cache misses.

## Trade-offs

A faster version stores all entries in one array allocated up front, with 32-bit `prev` and `next` indices instead of pointers, and uses an open-addressing table for the index. Nothing is allocated after construction, and entries sit close together.

## Follow-up questions

- How would you make it thread-safe? A `shared_mutex` doesn't help much, because `get` modifies the order. Split the keys over several independently locked shards, or use an approximate policy such as CLOCK, where a hit only sets a bit.
- When does LRU behave badly? A scan over more keys than the capacity evicts everything useful. LFU or segmented LRU resist that.
- Would you want an LRU cache on the critical path? Preferably not. The set of traded instruments is usually known at the start of the day, so you can load it all and index it by a small integer.
- How would you add expiry? Store a deadline in each entry and check it in `get`. Use a timer wheel if entries must also be removed promptly.
