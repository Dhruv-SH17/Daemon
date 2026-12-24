## Prerequisites

**What you should already know**

- Bit masks, and `std::countr_zero`
- What SIMD means: one instruction that works on many values at once
- `std::string_view` and `std::span`

**What to study first**

- [The FIX protocol](https://en.wikipedia.org/wiki/Financial_Information_eXchange), and its `tag=value` format
- [AVX](https://en.wikipedia.org/wiki/Advanced_Vector_Extensions), and what AVX2 added
- [The Intel Intrinsics Guide](https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html): look up the AVX2 load, compare and movemask functions for 8-bit values
- Why reading even one byte past the end of a buffer is a bug, though it often seems to work
- In Daemon: problem 6, Bit Toolkit and Price Level Bitmap

## Task

FIX is a text protocol that many brokers and exchanges use for orders. A message is a list of `tag=value` fields, and each field ends with the byte `0x01`, called SOH. Written with `|` for SOH:

```
8=FIX.4.4|35=D|55=VOD.L|38=100|
```

Write a function that finds every field, using AVX2 to look at 32 bytes at a time.

```cpp
struct FixField {
    std::uint32_t tag;        // the number before '='
    std::uint32_t value_pos;  // offset of the value's first byte in the message
    std::uint32_t value_len;  // length of the value, without the SOH
};

std::optional<std::size_t> index_fields(std::string_view msg, std::span<FixField> out);
```

## Requirements

- Write the fields to `out` in order, and return how many there are. An empty message has 0 fields.
- Only the first `=` in a field is a delimiter. A value may contain more of them. Any byte except SOH can be part of a value.
- Return `std::nullopt` if the message has more fields than `out` can hold, or is malformed. The contents of `out` are then unspecified. A message is malformed if:
  - its last byte isn't SOH,
  - a field has no `=`,
  - a tag isn't 1 to 9 decimal digits, or it starts with `0`,
  - a value is empty.
- **Never read outside the message**, not even to ignore what you read. Messages can have any length and alignment.
- On typical execution reports of about 300 bytes, be at least 1.3 times as fast as a simple byte-by-byte parser.

## Constraints

- Messages are shorter than 4 GiB.
- You don't need to check the FIX rules above the field level: the checksum, the body length, required tags, or binary data fields that contain SOH.
- The code is compiled with `-mavx2`, and `<immintrin.h>` is included in the starter. The judge's CPU supports AVX2.

## Example

For the message above, `index_fields` returns 4 and writes:

| tag | value_pos | value_len | value |
|---|---|---|---|
| 8 | 2 | 7 | `FIX.4.4` |
| 35 | 13 | 1 | `D` |
| 55 | 18 | 5 | `VOD.L` |
| 38 | 27 | 3 | `100` |

For `58=a=b=|`, there is one field, with tag 58 and the value `a=b=`.

## Why this matters

Finding delimiters is the first step in handling any text protocol, and a byte-by-byte loop is a poor fit for a modern CPU. The branch that ends each value is hard to predict, since values have different lengths. SIMD (one instruction working on many bytes) replaces it with a few instructions per block. simdjson uses the same technique for JSON.

The hard parts are at the edges: fields that cross from one block to the next, and the end of the buffer.
