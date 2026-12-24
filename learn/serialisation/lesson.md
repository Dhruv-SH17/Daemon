**Serialisation** turns a structure in memory into a sequence of bytes that you can send or store. **Deserialisation**, or decoding, does the reverse. Every message to and from an exchange goes through it, so it has to be exact, safe and fast.

## Why not send the struct?

The tempting shortcut is to send the struct's memory as it is:

```cpp
struct Quote {
    char side;           // offset 0, then 7 bytes of padding
    std::int64_t price;  // offset 8
    std::uint32_t qty;   // offset 16, then 4 bytes of padding
};
static_assert(sizeof(Quote) == 24);  // but the fields add up to 13
```

It goes wrong in four ways:

- **Padding.** The compiler leaves gaps so that each field is aligned. The other side may not use the same gaps, and they waste space. They can also leak whatever was in memory before.
- **Byte order.** The two machines may store integers in opposite orders.
- **Alignment.** Inside a packet, the message may start at any address. Reading a `std::int64_t` through a misaligned pointer is undefined behaviour.
- **Change.** Add one field, and every older program misreads the message.

A **wire format** fixes all this. It states the exact position, size and byte order of each field, whatever the language or machine.

## Byte order

The number 258 is `0x0102`. A machine can store it with either end first:

```text
big-endian      00 00 01 02     most significant byte first ("network order")
little-endian   02 01 00 00     least significant byte first (x86-64, and most ARM systems)
```

Internet protocols and many exchange feeds, such as Nasdaq's ITCH, use big-endian. Others, including those based on Simple Binary Encoding (SBE), are usually little-endian, so there's nothing to swap on x86-64. Check the specification each time.

## Reading a field safely

Don't cast the buffer to a pointer to your struct. Copy the bytes into a variable, then swap if you need to:

```cpp
inline std::uint32_t load_be32(const std::byte* p) {
    std::uint32_t v;
    std::memcpy(&v, p, sizeof v);  // works at any address
    return __builtin_bswap32(v);   // big-endian to little-endian. std::byteswap in C++23
}
```

This looks like a function call, but with optimisation on, GCC turns it into a load and one `bswap` instruction, or a single `movbe` where the CPU has it. The safe version costs nothing.

Before you read, check that the bytes are there. A length from the network is input, not a promise, so compare it with what you've received. Write the check as `n > remaining`, not `position + n > size`, which can wrap round for a huge `n`.

## Kinds of format

| Format | Example | Decoding cost | Size |
|---|---|---|---|
| Text | FIX, JSON | Search for separators and convert digits: often hundreds of nanoseconds or more | Large |
| Fixed binary | ITCH, SBE | A few loads at known offsets: a few nanoseconds | Small |
| Variable binary | Protocol Buffers | A branch or more for each field | Often the smallest |

**FIX** is text made of `tag=value` pairs, with a separator byte after each. It's still common for sending orders. Its checksum is the sum of all the earlier bytes, modulo 256.

**Varints** store small numbers in few bytes, with 7 bits of the number in each byte, and one bit to say whether more follow. They save bandwidth. But the decoder can't know where the next field starts until it has read this one, and each length can be a mispredicted branch.

**Delta encoding** stores the difference from the last value. Prices in ticks move by small amounts, so each difference often fits in one byte. This suits storage well. On a lossy feed it's fragile, because one lost message makes every later value wrong.

## Lengths and framing

TCP delivers a stream of bytes with no message boundaries, so messages need **framing**. The common way is to put the length first. The reader waits for the length, then for that many bytes.

When you write, you don't know the length until the body is finished. So leave a gap, write the body, then go back and fill it in. This is **backpatching**.

UDP keeps each packet whole, but several messages are often packed into one, so they still have lengths.

## Versions

Formats change while old programs are still running. One rule covers most cases: **only add fields at the end, and always say how long the body is.**

- A new program reading an old message sees a short body, and uses a default for what's missing.
- An old program reading a new message reads the fields it knows, then skips to the end by the length in the message, not by the size it expected.

Never change the meaning of an existing field. Give it a new one, and stop using the old.

## Common mistakes

- **`reinterpret_cast<const Msg*>(buffer)`.** It often works on x86-64, until the compiler uses an instruction that needs alignment, or relies on the aliasing rules.
- **`#pragma pack` as a cure for everything.** It removes the padding. Byte order and version problems stay, and taking a pointer or reference to a packed field can still be misaligned.
- **Shifting a byte without widening it.** `b << 24` on a promoted `int` can move a 1 into the sign bit, which then spreads when you convert to 64 bits. Cast to an unsigned type of the final width first.
- **Sending prices as `double`.** Use an integer and a fixed scale, such as ten-thousandths.
- **Trusting the length field.**

## In an interview

You may be asked to write a parser, or to say why a cast is wrong. Give the reasons in order: alignment, padding, byte order, aliasing, versions. Then show the `memcpy`.

A good sentence: "I `memcpy` into a local variable. It compiles to the same single load as the cast, and it's defined at any address." If you're asked to design a format, ask about size, speed and who else reads it. For an internal low-latency link, choose fixed-size little-endian fields with a length and a type in front.
