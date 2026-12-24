## Task

Write the opposite of a binary parser: a writer that builds length-prefixed, big-endian messages in a buffer that you're given.

```cpp
class WireWriter {
public:
    explicit WireWriter(std::span<std::byte> buffer);

    template <class T> void put(T value);                  // sizeof(T) bytes, big-endian
    void put_text(std::string_view text, std::size_t width);  // padded with spaces

    void begin_message();
    void end_message();

    bool ok() const;
    std::size_t size() const;  // bytes written so far
};
```

## Requirements

- `T` is any integer type of 1, 2, 4 or 8 bytes, signed or unsigned, including `char` but not `bool`.
- `put_text` writes the text, then spaces up to `width` bytes.
- `begin_message` leaves room for a 2-byte big-endian length. `end_message` fills it in with the number of bytes written since. The length doesn't count itself. Messages don't nest, and the two calls always come in pairs.
- Three things are errors: a write that doesn't fit in the buffer, text longer than `width`, and a message of more than 65,535 bytes.
- After an error, `ok()` is `false` for good. Every later call does nothing, and so does the call that failed: it writes no bytes, and `size()` doesn't change.
- Never write outside the buffer. No memory is allocated.

The caller can therefore write a whole message and check `ok()` once at the end.

## Example

```cpp
std::array<std::byte, 64> buf;
WireWriter w(buf);
w.begin_message();
w.put('X');
w.put(std::uint32_t{258});
w.put_text("AB", 4);
w.end_message();
// 00 09  58  00 00 01 02  41 42 20 20
w.size();  // 11
```
