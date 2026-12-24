## Task

A **varint** stores small numbers in few bytes. Each byte holds 7 bits of the number, lowest bits first. The top bit of a byte is 1 if more bytes follow. Write the encoder and decoder, and the **zigzag** mapping that makes small negative numbers small too.

```cpp
std::size_t put_varint(std::span<std::byte> out, std::uint64_t value);
std::size_t get_varint(std::span<const std::byte> in, std::uint64_t& value);

std::uint64_t zigzag(std::int64_t x);
std::int64_t unzigzag(std::uint64_t x);
```

## Requirements

- `put_varint` writes the value in as few bytes as possible, and returns how many. 0 takes one byte, and the largest value takes 10. If it doesn't fit in `out`, return 0 and write nothing.
- `get_varint` reads one varint from the front of `in`, and returns how many bytes it used. It returns 0, and leaves `value` alone, if:
  - the input ends before the varint does, or
  - the value doesn't fit in 64 bits.
- Decoding accepts encodings that are longer than they need to be, such as `80 00` for 0, as long as they're at most 10 bytes.
- `zigzag` maps 0, -1, 1, -2, 2 to 0, 1, 2, 3, 4, and so on for every `int64_t`. `unzigzag` reverses it.

## Example

```cpp
put_varint(out, 300);  // 2 bytes: AC 02
zigzag(-3);            // 5
```

300 is `10 0101100` in binary. The low 7 bits, `0101100`, go first with the top bit set, giving `AC`. The rest, `10`, gives `02`.
