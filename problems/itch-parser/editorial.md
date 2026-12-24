## Approach

Keep `consumed` pointing at the start of the current message. Move it only after the message has been handled or skipped. Every early return is then correct without extra bookkeeping.

The checks form a chain. The buffer holds the 2-byte length. The buffer holds the whole body. The body is at least as long as its type needs. After those three, every field offset is known to be in range, so the field reads need no checks of their own.

Write the size check as `left - 2 < length`, not `pos + 2 + length > size`. Here the lengths are only 16 bits, so both work. With a 64-bit length from the wire, the addition could wrap round and pass the check.

## Reading integers

| Method | Verdict |
|---|---|
| `*reinterpret_cast<const uint32_t*>(p)` | Undefined behaviour: it breaks strict aliasing, and alignment too if `p` is misaligned |
| Packed struct overlay | Common in practice, but relies on compiler extensions and still needs byte swaps |
| `memcpy`, then swap the bytes | Correct. `std::byteswap` is C++23, so in C++20 GCC and Clang code often uses `__builtin_bswap32` |
| Shift and OR the bytes | Correct on any machine, whatever its byte order |

Convert each byte to an unsigned type before shifting. Plain `char` is signed on x86-64 Linux, so going through it sign-extends any byte of `0x80` or above, which sets all the higher bits.

At `-O2`, GCC and Clang can recognise the shift-and-OR pattern for 4 and 8 bytes and emit a load with a byte swap. Check the assembly if it matters.

## Truncation is not an error

TCP is a byte stream, so a read can end anywhere, including between the two length bytes. `need_more` tells the caller to keep the tail and read again. `bad_length` means the stream can no longer be trusted, because without a correct length there's no way to find the next message.

Unknown types are skipped, and longer bodies accepted, so that the parser survives a protocol upgrade.

## Complexity

O(1) work per message, with no allocation. The symbol is a view, so the handler must copy it if it needs it after the buffer is reused.

## Follow-up questions

- **How would you make it faster?** Test for the common types first, avoid copying, and let the handler inline. A table indexed by type can replace the size switch. Measure on a real capture, because the mix of message types decides how well the branches predict.
- **What if the feed is UDP?** Each datagram normally holds whole messages, so a truncated message is an error, not a reason to wait.
- **How would you test this?** Cut a valid stream at every offset, fuzz it with random bytes under AddressSanitizer, and compare against a simple reference.
- **What's the risk of a `string_view` in the message?** It dangles once the buffer is freed, and shows other data once the buffer is overwritten. A `std::array<char, 8>` is a cheap copy, and safer if messages are queued.
