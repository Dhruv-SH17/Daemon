## Task

TCP numbers every byte with a 32-bit counter that wraps from `0xffffffff` to 0. On a busy 10 Gbit/s link that takes under 4 seconds, so an ordinary `<` isn't enough.

```cpp
bool seq_before(std::uint32_t a, std::uint32_t b);
bool in_window(std::uint32_t seq, std::uint32_t start, std::uint32_t size);
std::uint64_t unwrap(std::uint32_t seq, std::uint64_t reference);
```

## Requirements

- `seq_before` returns whether `a` comes before `b`, given that they're less than 2^31 apart in one direction or the other. Equal numbers aren't before each other.
- `in_window` returns whether `seq` is one of the `size` numbers starting at `start`. The window may wrap, and may be any size, including 0.
- `unwrap` returns the 64-bit number whose low 32 bits are `seq` and which is nearest to `reference`. It may be before or after it. The tests never ask for a result below 0, or for a tie.
- Use no undefined behaviour. Signed overflow is undefined, but in C++20 converting an unsigned number to a signed type of the same size is well defined.

## Example

```cpp
seq_before(0xfffffff0, 0x00000010);      // true: 32 bytes later, after a wrap
in_window(0x00000005, 0xfffffff0, 100);  // true
unwrap(0x00000010, 0x1fffffff0);         // 0x200000010
unwrap(0xfffffff0, 0x200000010);         // 0x1fffffff0
```
