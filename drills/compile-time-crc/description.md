## Task

CRC-32 is a checksum used by Ethernet, zip files and several market data formats. Make the compiler build its lookup table, so that nothing is computed at start-up.

```cpp
constexpr std::array<std::uint32_t, 256> make_crc_table();
inline constexpr std::array<std::uint32_t, 256> kCrcTable = make_crc_table();

constexpr std::uint32_t crc32(std::string_view data);
```

The algorithm:

- **Table:** entry `i` starts as `i`. Then, 8 times: if the lowest bit is 1, shift right by one and XOR with `0xEDB88320`. Otherwise just shift right by one.
- **Checksum:** start with `crc = 0xFFFFFFFF`. For each byte `b`, `crc = table[(crc ^ b) & 0xFF] ^ (crc >> 8)`. The result is `crc ^ 0xFFFFFFFF`.

## Requirements

- Both functions work in constant expressions, and `crc32` also works at run time.
- Bytes of 128 and above are handled correctly.

## Example

```cpp
static_assert(crc32("123456789") == 0xCBF43926);
```
