## Task

In a direct-mapped cache, each line of memory can go in only one slot: its line number modulo the number of slots. Count the misses for a list of addresses.

```cpp
std::size_t count_misses(std::span<const std::uint64_t> trace, std::size_t slots, std::size_t line_size);
```

## Requirements

- The cache starts empty.
- Each access that finds its line in the cache is a hit. Otherwise, it's a miss, and the line replaces whatever was in its slot.
- `slots` and `line_size` are powers of two, and each is at least 1.
- Every access reads one byte, so it never crosses a line.

## Example

With 4 slots of 16 bytes:

```cpp
count_misses({0, 4, 16, 0}, 4, 16);    // 2: 4 and the last 0 are hits
count_misses({0, 64, 0, 64}, 4, 16);   // 4: both lines need slot 0
```
