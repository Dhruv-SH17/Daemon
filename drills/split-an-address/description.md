## Task

A cache looks up an address in three parts: the offset within the line, the set, and the tag. Write the split for a cache of any shape.

```cpp
struct CacheShape   { std::size_t size, ways, line; };         // size and line in bytes
struct AddressParts { std::uint64_t tag, set, offset; };

constexpr std::size_t set_count(CacheShape c);
constexpr AddressParts split(std::uint64_t addr, CacheShape c);
constexpr std::uint64_t join(AddressParts p, CacheShape c);    // the inverse of split
```

## Requirements

- The offset is the lowest bits, then the set, then the tag.
- `line` and the number of sets are powers of two. `size` and `ways` may not be.
- `join(split(addr, c), c) == addr` for every address.
- Everything works in constant expressions.

## Example

```cpp
constexpr CacheShape l1{48 * 1024, 12, 64};
set_count(l1);         // 64
split(0x12345, l1);    // tag 0x12, set 13, offset 5
```
