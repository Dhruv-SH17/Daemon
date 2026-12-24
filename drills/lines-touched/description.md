## Task

Work out how many 64-byte cache lines an object covers, given where it starts.

```cpp
constexpr std::size_t lines_touched(std::uint64_t addr, std::size_t size);
constexpr std::size_t straddlers(std::uint64_t base, std::size_t elem_size, std::size_t count);
```

## Requirements

- `lines_touched` returns the number of lines that hold at least one byte of the object at `addr`. An object of size 0 touches none.
- `straddlers` returns how many of the `count` elements of an array at `base` touch more than one line. `elem_size` is at least 1.
- No address goes past the end of the 64-bit range.
- Both work in constant expressions.

## Example

```cpp
lines_touched(0, 64);    // 1
lines_touched(60, 8);    // 2: bytes 60 to 67
straddlers(0, 24, 8);    // 2: the elements at 48 and at 120
straddlers(0, 32, 8);    // 0
```
