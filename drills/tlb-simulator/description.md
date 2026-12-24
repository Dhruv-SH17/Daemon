## Task

A translation lookaside buffer (TLB) caches recent translations from virtual pages to physical pages. Simulate a small one, in which an entry can go in any slot, with least recently used (LRU) replacement. Only track which pages are present, not what they map to.

```cpp
class Tlb {
public:
    explicit Tlb(std::size_t entries);                    // at least 1
    bool access(std::uint16_t asid, std::uint64_t va);    // true for a hit
    void invalidate(std::uint16_t asid, std::uint64_t va);
    void flush(std::uint16_t asid);
    std::size_t size() const;                             // entries in use
};
```

The address space id (`asid`) says which process an entry belongs to, so that the TLB needn't be emptied on every context switch.

## Requirements

- Pages are 4 KiB. Any address in a page uses the same entry.
- `access` is a hit only if the same `asid` has used the same page and the entry is still there. On a miss, it adds the entry, and replaces the least recently used one if the TLB is full.
- `invalidate` removes the entry for the page that contains `va` in that address space, if there is one.
- `flush` removes every entry of that address space, and leaves the others and their order alone.
- Time proportional to the number of entries is fine for every function.

## Example

```cpp
Tlb t(2);
t.access(1, 0x1000);   // miss
t.access(1, 0x1FF8);   // hit: same page
t.access(2, 0x1000);   // miss: another process
t.access(1, 0x5000);   // miss: evicts process 1's page 0x1000
```
