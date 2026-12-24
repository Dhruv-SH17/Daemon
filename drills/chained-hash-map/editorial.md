Every operation starts with the same two steps: find the bucket, then walk the list.

Two details cause most bugs:

- **Erase.** Walking with a pointer to the link (`Node**`) means that removing the first node and removing any other are the same code.
- **Growth.** Each node's bucket depends on the table size, so every node has to be placed again. Save `next` first. The nodes don't move in memory, which is why pointers stay valid. `std::unordered_map` makes the same promise for the same reason.

Average time is O(1) while the load factor (entries per bucket) is bounded. The worst case is O(n), if every key lands in one bucket. The cost in practice is cache misses: one for the bucket, then one for each node. That's what [Flat Hash Map for Order Ids](/problems/flat-hash-map) removes.

**Say it aloud:** "Chaining gives me stable pointers and simple deletion. I pay with an allocation per insert and an extra cache miss per lookup."
