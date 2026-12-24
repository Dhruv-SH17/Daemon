## Approach

Work through the message in blocks of 64 bytes, using two AVX2 loads per block.

1. Compare every byte with SOH, and collect the results in a 64-bit mask, one bit per byte. Do the same for `=`.
2. Loop over the set bits of the SOH mask. Each one ends a field.
3. The field's `=` is the lowest bit left in the `=` mask, as long as it's below the SOH. Then clear all the `=` bits below the SOH, which also drops any inside the value.

So there is one iteration per field, however long the value is.

## Fields that cross blocks

Two things carry over from one block to the next: where the current field starts, and where its first `=` is, if it has been seen. After the last SOH in a block, a remaining `=` bit belongs to the unfinished field, so save its position.

If you leave this out, short test messages still pass, because they fit in one block.

## The tail

The last block is usually partial. Loading 32 bytes there would read past the message. Masking off the extra bits afterwards gives the right answer, but the read itself is the bug: if the buffer ends at the end of a page and the next page isn't mapped, the program crashes. AddressSanitizer catches it too.

The reference copies the remainder into a zeroed 64-byte buffer. The alternatives:

- Make the owner of the buffer guarantee some readable padding after the data. That's the fastest, and simdjson does it, but it's part of the interface.
- Finish with a scalar loop, which means maintaining two versions of the logic.
- Load the *last* 32 bytes, overlapping the previous block. That needs a message of at least 32 bytes.

## Details that catch people out

- `_mm256_movemask_epi8` returns a signed `int`. If byte 31 matches, the value is negative, and widening it to 64 bits fills the upper half with ones. Convert to `std::uint32_t` first.
- `std::countr_zero(0)` is 64, so check for an empty mask before using the result.

## Measured effect

Messages of about 316 bytes with 20 fields, at `-O2` on the machine this was written on (Zen 5):

| Version | Time per message |
|---|---|
| Byte by byte | about 176 ns |
| AVX2 | about 66 ns, or 2.7x faster |

An earlier version of the benchmark gave every value an almost constant length. The gain was then only 1.6x, because the CPU learned the pattern and predicted the byte-by-byte loop well. Benchmark with realistic, varied data.

## Complexity

O(n) for both. The work is roughly n/64 block steps plus one step per field. With very short fields the per-field work dominates, and SIMD helps less.

## Follow-up questions

- How would you make reading a tag faster? Most tags have 1 to 4 digits. You can load the bytes before the `=` as one integer, and convert them with a few multiplications (SWAR, or SIMD within a register).
- Do you need every field? Often not. If you only want a few tags, scan for them and stop early, or remember where they were in the previous message, as counterparties tend to send fields in the same order.
- What would AVX-512 change? `_mm512_cmpeq_epi8_mask` returns a 64-bit mask directly, and masked loads handle the tail without a copy.
- Why not call `memchr` for each delimiter? glibc's version uses SIMD too, but each call has a fixed cost, which adds up when fields are short.
- Why do exchanges offer binary protocols? Fixed offsets need no delimiter search and no text-to-number conversion.
