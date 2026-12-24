## Task

IPv4, UDP and TCP all protect their headers with the same checksum. Compute it, and check a block that already contains one.

```cpp
std::uint16_t internet_checksum(std::span<const std::byte> data);
bool checksum_ok(std::span<const std::byte> data);
```

The checksum is defined like this:

1. Read the data as 16-bit **big-endian** words, and add them up. If the length is odd, act as if one zero byte followed.
2. While the sum doesn't fit in 16 bits, add the part above the low 16 bits back into the low 16 bits.
3. Flip every bit of the result.

## Requirements

- `internet_checksum` returns the checksum as an ordinary number. The caller will store it in the packet in big-endian order.
- `checksum_ok` is given a block whose checksum field is already filled in, at an even offset. It returns whether the block is intact.
- Any length up to 1 MiB must work, including 0. Don't read outside the span, which may start at any address.

## Example

This is a real 20-byte IPv4 header, with its checksum field (bytes 10 and 11) set to zero:

```
45 00 00 73 00 00 40 00 40 11 00 00 c0 a8 00 01 c0 a8 00 c7
```

`internet_checksum` returns `0xb861`. With `b8 61` written into the field, `checksum_ok` returns `true`.
