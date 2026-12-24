## Task

A full ring buffer was copied to disk from index 0, although the oldest message was somewhere in the middle. The sequence numbers therefore increase, drop once at most, and then increase again. Find the index of a sequence number.

```cpp
std::ptrdiff_t find_seq(const std::vector<std::uint64_t>& dump, std::uint64_t seq);
```

## Requirements

- `dump` is a strictly increasing list that has been rotated by any amount, including 0. All its values are different.
- Return -1 if `seq` isn't there.
- O(log n) per call, with up to 1,000,000 entries.

## Example

```cpp
find_seq({7, 8, 9, 4, 5, 6}, 5);  // 4
find_seq({7, 8, 9, 4, 5, 6}, 3);  // -1
```
