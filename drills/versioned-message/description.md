## Task

Exchanges add fields to their messages over time. Write a decoder for a trade message that works with old, current and future versions, without being changed.

Every message starts with an 8-byte header. All integers are **little-endian**.

| Offset | Size | Header field |
|---|---|---|
| 0 | 2 | `block_length`: size of the body in bytes |
| 2 | 2 | `template_id`: the message type. 7 is a trade |
| 4 | 2 | `schema_id`: ignored here |
| 6 | 2 | `version`: ignored here |

The body follows. A field can only be added at the end:

| Offset in body | Size | Trade field | Present since |
|---|---|---|---|
| 0 | 8 | `price`, signed | version 0 |
| 8 | 4 | `qty`, unsigned | version 0 |
| 12 | 1 | `aggressor`: `'B'` or `'S'` | version 1 |
| 13 | 8 | `match_id`, unsigned | version 2 |

```cpp
struct Trade {
    std::int64_t price = 0;
    std::uint32_t qty = 0;
    char aggressor = '?';        // '?' if the message has no such field
    std::uint64_t match_id = 0;  // 0 if the message has no such field
};

enum class Status { trade, other, need_more, bad };
struct Decoded { Status status; std::size_t consumed; Trade trade; };

Decoded decode(std::span<const std::byte> in);
```

## Requirements

Apply the first rule that fits:

1. The header or the body isn't all there yet: return `need_more`, with `consumed` 0.
2. `template_id` isn't 7: return `other`, with `consumed` covering the header and the body, so that the caller can skip it.
3. The body is shorter than version 0 of a trade, 12 bytes: return `bad`, with `consumed` 0.
4. Otherwise return `trade`, with `consumed` covering the header and the body.

- A field is present if it lies completely within `block_length`. Otherwise it keeps its default.
- Ignore any extra bytes at the end of the body.
- `trade` keeps its default values unless the status is `trade`.
- The data can start at any address, so don't cast it to a struct pointer.

## Example

```text
0C 00 07 00 01 00 00 00                 body of 12 bytes, a trade, version 0
E8 03 00 00 00 00 00 00  0A 00 00 00    price 1000, qty 10
```

This gives `{trade, 20, {1000, 10, '?', 0}}`.
