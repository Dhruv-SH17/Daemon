## Part 1

The original loses 12 bytes to padding, because each 4-byte member sits before an 8-byte one. Putting the 8-byte members first removes the gaps: 4 × 8 + 3 × 4 = 44, rounded up to 48.

The rest comes from choosing types by range:

| Member | Type | Bytes |
|---|---|---|
| `id`, `price`, `timestamp` | 64-bit | 24 |
| `quantity` | `uint32_t`, up to 4,294,967,295 | 4 |
| `instrument` | `uint16_t`, up to 65,535 | 2 |
| `side`, `type` | enums on `uint8_t` | 2 |

That's exactly 32, with no padding. The signed versions of `quantity` and `instrument` would be the same size but couldn't hold the largest values.

**Why `alignas(32)`?** With 8-byte alignment, an order could start 48 bytes into a cache line and finish in the next one. A 32-byte object at a multiple of 32 always fits in one half of a line. Since C++17, `new` and `std::allocator` respect this alignment.

## Part 2

Walk through the members, round the offset up to each alignment, then add the size. The struct's alignment is the largest of its members' alignments, and its size is rounded up to that, because consecutive array elements must all be aligned.

For `smallest_size` there's no need to try orderings. Imagine the members sorted by descending alignment. Every size is a multiple of its own alignment, so after each member the offset is a multiple of that alignment, and also of every smaller power of two. No gaps appear, so only the end is padded. No ordering can do better, since the size must be at least the sum and a multiple of the largest alignment.

Both functions take O(n) time and O(1) space.

## Trade-offs

- Smaller types need care where they're used. Multiplying two `uint32_t` values can wrap, so convert to 64 bits before computing a notional value.
- Packing removes padding but can leave members misaligned. Taking a pointer to a misaligned member and reading through it is undefined behaviour.
- Size isn't everything. Members that are read together should be on the same line. Members written by different threads should be on different ones, even if that costs padding.

## Follow-up questions

- Why doesn't the compiler reorder members for you? The standard says that members declared later have higher addresses (before C++23, only within the same access level). C interoperability and binary formats depend on it.
- How can you see the layout? Use `offsetof` in a `static_assert`, the `pahole` tool, or Clang's `-Xclang -fdump-record-layouts`.
- How would you make a scan over prices faster still? Store each member in its own array (structure of arrays). A line then holds 8 prices rather than 2 orders.
- What do bit-fields cost? Reading one takes a shift and a mask, and you can't take its address. Adjacent bit-fields also share a memory location, so two threads writing to neighbours is a data race.
