## Prerequisites

**What you should already know**

- Reading big-endian integers from bytes
- `std::span` and `std::string_view`
- Why code must never trust a length that came from outside

**What to study first**

- [Strict aliasing](https://en.cppreference.com/w/cpp/language/reinterpret_cast#Type_accessibility)
- Length-prefixed messages: each one starts with its size, so a reader can skip types it doesn't know
- Unsigned subtraction, and how a bounds check can wrap around
- In Daemon: problem 5, Big-Endian Field Reader

## Task

Write a parser for a binary market data stream. The format is a simplified one made up for this exercise, in the style of exchange protocols such as Nasdaq's ITCH.

```cpp
enum class ParseStatus { complete, need_more, bad_length, bad_field };

struct ParseResult {
    ParseStatus status;
    std::size_t consumed;  // bytes the caller can discard
    std::size_t handled;   // messages passed to the handler
    std::size_t unknown;   // messages skipped because of their type
};

template <class Handler>
ParseResult parse(std::span<const std::byte> buffer, Handler&& handler);
```

## Format

Each message is a 2-byte length, followed by that many bytes of body. The length doesn't count itself. The first byte of the body is the type. All integers are unsigned and **big-endian** (most significant byte first), with no padding.

| Type | Struct | Body, in order (sizes in bytes) | Body size |
|---|---|---|---|
| `'A'` | `AddOrder` | type (1), time (6), id (8), side (1), qty (4), symbol (8), price (4) | 32 |
| `'E'` | `Execute` | type (1), time (6), id (8), qty (4) | 19 |
| `'X'` | `Cancel` | type (1), time (6), id (8), qty (4) | 19 |
| `'D'` | `Delete` | type (1), time (6), id (8) | 15 |

- `side` is the character `'B'` or `'S'`.
- `symbol` is 8 characters, padded on the right with spaces. `AddOrder::symbol` is a `std::string_view` into the input buffer with the trailing spaces removed. Any other spaces stay.

## Rules

Start at the beginning of the buffer and apply these steps in this order to each message:

1. If no bytes are left, stop with `complete`.
2. If fewer than 2 bytes are left, stop with `need_more`.
3. If the length is 0, stop with `bad_length`.
4. If the whole body isn't in the buffer yet, stop with `need_more`. This applies even if the part that is there already looks wrong.
5. If the type isn't in the table, skip the message and add 1 to `unknown`.
6. If the length is less than the body size in the table, stop with `bad_length`.
7. If the type is `'A'` and the side is not `'B'` or `'S'`, stop with `bad_field`.
8. Otherwise call `handler.on(message)` with the matching struct, and add 1 to `handled`. If the body is longer than the table says, ignore the extra bytes. This lets the exchange add fields at the end.

When parsing stops, `consumed` is the offset of the first message that was neither handled nor skipped. For `complete`, that's the buffer's size.

## Constraints

- Never read outside `buffer`. The tests use exactly sized heap buffers under AddressSanitizer.
- The buffer may start at any address, so its fields may be misaligned. It may also be empty.
- `parse` must not allocate memory.
- The handler has `on` overloads for all four structs, and doesn't throw.

## Example

```text
00 0F 44 00 00 00 00 00 05 00 00 00 00 00 00 00 2A   Delete, time 5, id 42
00 03 5A 01 02                                       type 'Z': unknown, skipped
00 13 58 00                                          Cancel, but only 2 of its 19 bytes
```

The result is `{need_more, 22, 1, 1}`. The caller keeps the last 4 bytes, appends the next read, and calls `parse` again.

## Why this matters

Parsing is the first step in a trading system's hot path. It also handles input from outside the process, so a length field you trust without checking can crash it or worse. A good answer is fast because it does little work, and safe because every read follows a check that covers it.
