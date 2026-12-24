## Task

After a gap, you ask for a **snapshot**: the whole state as it was after message number `N`. Live updates keep arriving while you wait, so you hold them in a buffer. When the snapshot comes, decide which of those updates to apply on top of it.

```cpp
struct Update { std::uint64_t seq; int value; };

std::optional<std::vector<Update>> replay(std::uint64_t snapshot_seq, std::vector<Update> buffered);
```

`snapshot_seq` is the number of the last update that the snapshot already includes.

## Requirements

- Return the updates to apply, in sequence order, each exactly once.
- Leave out the updates that the snapshot already includes.
- The updates to apply must start at `snapshot_seq + 1` and have no numbers missing. If they don't, return `std::nullopt`: this snapshot can't be used with this buffer.
- If there's nothing left to apply, return an empty vector. The snapshot is already up to date.
- `buffered` may be out of order and may hold duplicates, because it was filled from two lines. Two updates with the same `seq` are identical.
- `snapshot_seq` is less than the largest `uint64_t`.

## Example

```cpp
replay(5, {{7, 70}, {5, 50}, {6, 60}, {7, 70}});  // {6, 60}, {7, 70}
replay(5, {{7, 70}, {8, 80}});                    // nullopt: 6 is missing
replay(9, {{7, 70}, {8, 80}});                    // empty
```
