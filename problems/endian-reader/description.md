## Prerequisites

**What you should already know**

- Pointers, arrays, and how an integer is made up of bytes
- Bit shifts, and bitwise AND and OR
- Basic function templates

**What to study first**

- [Endianness](https://en.wikipedia.org/wiki/Endianness), the order in which an integer's bytes are stored
- [Strict aliasing](https://en.cppreference.com/w/cpp/language/reinterpret_cast#Type_accessibility): why you can't read a buffer through any pointer type you like
- [`std::span`](https://en.cppreference.com/w/cpp/container/span) and [`std::byte`](https://en.cppreference.com/w/cpp/types/byte)

## Task

Write a reader that takes fields one at a time from a binary message. The integers are big-endian, meaning that the most significant byte comes first. x86-64 is little-endian, so the bytes need reversing.

```cpp
class ByteReader {
public:
    explicit ByteReader(std::span<const std::byte> data) noexcept;

    template <class T>
    bool read(T& out) noexcept;                  // sizeof(T) bytes, big-endian
    bool read_u48(std::uint64_t& out) noexcept;  // 6 bytes, big-endian
    bool read_text(std::size_t n, std::string_view& out) noexcept;  // n bytes, trailing spaces removed
    bool skip(std::size_t n) noexcept;

    std::size_t remaining() const noexcept;      // bytes not yet consumed
};
```

## Requirements

- `T` is any integer type of 1, 2, 4 or 8 bytes, signed or unsigned, including `char` but not `bool`. Signed values are in two's complement.
- Each function returns `true` and consumes the bytes if enough remain. Otherwise it returns `false`, consumes nothing and leaves `out` unchanged.
- `n` can be any `std::size_t`, including 0 and the largest.
- `read_text` removes spaces from the end only. The view points into the original data, and is empty if the field is all spaces.
- Fields can start at any address, so there must be no misaligned access. There must be no other undefined behaviour either.
- Nothing allocates memory.

The data outlives the reader and any views it returns.

## Example

```cpp
// The data is 00 00 01 02 41 42 20 20
std::uint32_t x;
std::string_view s;
r.read(x);          // true, x == 258
r.read_text(4, s);  // true, s == "AB"
r.skip(1);          // false: nothing left
```

One of the sample tests decodes a 36-byte Add Order message, with the same fields as Nasdaq's ITCH 5.0 feed.

## Why this matters

Decoding exchange feeds is everyday work in a trading system, and many feeds use big-endian fields at unaligned offsets. The 6-byte integer is there because ITCH timestamps use one.

Code that casts the buffer pointer often passes its tests on x86, then breaks when the optimiser takes advantage of the undefined behaviour. Interviewers use this task to check that you know why, and that you never trust a length without checking it.
