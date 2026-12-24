## Task

An x86-64 CPU with four-level paging splits a 48-bit virtual address into four table indices of 9 bits each, and a 12-bit offset.

```
 63      48 47    39 38    30 29    21 20    12 11      0
 | copies  |  pml4  |  pdpt  |   pd   |   pt   |  offset |
 | of bit  |        |        |        |        |         |
 |  47     |        |        |        |        |         |
```

Write the split, its inverse, and a check for valid addresses.

```cpp
struct VaParts { unsigned pml4, pdpt, pd, pt, offset; };

constexpr VaParts split_va(std::uint64_t va);
constexpr std::uint64_t join_va(VaParts p);
constexpr bool is_canonical(std::uint64_t va);
```

## Requirements

- `split_va` ignores bits 48 to 63.
- `join_va` returns the **canonical** address: bits 48 to 63 are copies of bit 47.
- `is_canonical` says whether bits 48 to 63 are all copies of bit 47. The CPU raises a fault for any other address.
- Everything works in constant expressions.

## Example

```cpp
split_va(0x0000'7FFF'FFFF'F123);  // {255, 511, 511, 511, 0x123}
split_va(0x20'1000);              // {0, 0, 1, 1, 0}
is_canonical(0x0000'8000'0000'0000);  // false: bit 47 is set, the ones above aren't
```
