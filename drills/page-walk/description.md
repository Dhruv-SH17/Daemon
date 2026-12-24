## Task

Translate a virtual address to a physical one by walking simulated x86-64 page tables with four levels.

```cpp
struct PhysicalMemory {                              // provided
    std::vector<std::uint64_t> words;                // 8 bytes each
    mutable int reads = 0;
    std::uint64_t read(std::uint64_t address) const; // address is a multiple of 8
};

std::optional<std::uint64_t> translate(const PhysicalMemory& mem, std::uint64_t root, std::uint64_t va);
```

`root` is the physical address of the top table. On a real CPU, it's in the register `CR3`.

## The tables

A table is 512 entries of 8 bytes. The four levels are indexed by bits 39 to 47, 30 to 38, 21 to 29, and 12 to 20 of the virtual address. In each entry:

| Bits | Meaning |
|---|---|
| 0 | Present. If it's 0, there is no mapping |
| 7 | Huge. In the second level the entry maps a 1 GiB page, and in the third a 2 MiB page, instead of pointing to a table |
| 12 to 51 | Physical address of the next table, or of the page |
| all others | Other flags. Ignore them |

## Requirements

- Return the physical address, or `std::nullopt` if an entry on the way isn't present.
- In the last level, bit 7 has another meaning, so ignore it. It's never set in the first level.
- For a huge page, ignore the address bits that lie below the page size. One of them is used as a flag.
- Read each entry once, and none that you don't need: 4 reads for a 4 KiB page, 3 for 2 MiB, 2 for 1 GiB.
- `va` is canonical. The tables are always inside `mem`.

## Example

If the walk ends at an entry with the value `0x5003` (page `0x5000`, present and writable), then a virtual address that ends in `0x123` translates to `0x5123`.
