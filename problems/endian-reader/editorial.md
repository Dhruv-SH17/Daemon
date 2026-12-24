## Approach

Keep a `std::span` of the bytes that are left. Each read checks the length, builds the value, and shrinks the span. One private function, templated on the number of bytes, serves every integer width, including 6.

Building the value with shifts means "the first byte is the most significant" whatever the machine's byte order is, so there's no need to check `std::endian::native`.

## Why the cast is wrong

```cpp
auto x = *reinterpret_cast<const std::uint32_t*>(p);  // undefined behaviour
```

- **Alignment.** `p` may not be a multiple of 4. A plain x86 `mov` allows that, but the compiler may assume that `p` is aligned, and use vector instructions that fault when it isn't.
- **Strict aliasing.** There is no `uint32_t` object there, only bytes. The compiler may assume that a `uint32_t` read isn't affected by writes made through unrelated types, and reorder them. The exceptions are `char`, `unsigned char` and `std::byte`, which can look at any object. That's why `read_text` may cast to `const char*`.

`std::memcpy` into a local variable followed by a byte swap is the other correct answer. Compilers turn a small fixed-size `memcpy` into a single load. C++23 adds `std::byteswap`; before that, GCC and Clang have `__builtin_bswap32`.

There's a third trap in the shifts themselves. A `uint8_t` is promoted to `int` before it's shifted, so `b << 24` can produce a negative number, which then sign-extends when you widen it to 64 bits. Convert to the wide unsigned type first.

## Bounds checks

`position + n > size` looks fine but wraps around when `n` is huge, and the check then passes. Comparing `n` with the bytes that remain can't overflow. This matters when `n` comes from the message itself.

Every operation takes O(1) time, apart from trimming spaces, which is O(n).

## Going faster

Checking each field costs a branch, though a well predicted one. For a message with a fixed layout, check the total length once and then read each field at a known offset without checks.

## Follow-up questions

- Could you overlay a packed struct on the buffer? Many systems do. Packing deals with alignment, but not with strict aliasing, so they rely on compiler flags or attributes, and must still swap each field.
- Why is `read_text` better than returning a `std::string`? It never copies or allocates. The cost is that the view dies with the buffer, so copy the symbol if you keep it.
- What about formats that are already little-endian? SBE (Simple Binary Encoding), which CME uses for market data, is little-endian by default. On x86 a read is then just a `memcpy`.
- How would you report errors in a long decode? Set a failed flag, make later reads do nothing, and check it once at the end.
