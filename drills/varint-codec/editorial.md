Encoding is a loop that peels off 7 bits at a time. Decoding is where the bugs are, because the input can't be trusted:

- The buffer can end in the middle of a number, so check the size on every byte.
- Ten bytes hold 70 bits. The tenth may only carry one more bit, so it must be 0 or 1. Without that check, bad input silently gives the wrong number.
- `(b & 0x7F) << 35` is undefined behaviour if `b` is a 32-bit integer. Widen it first.

Without zigzag, -1 is a huge unsigned number and takes 10 bytes. With it, -1 becomes 1 and takes one byte.

Google's Protocol Buffers uses this exact format. It saves space, but the decoder has to inspect every byte, and each length is a possible branch mispredict. That's why low-latency feeds prefer fixed-width fields.

**Say it aloud:** "Varints trade CPU for bandwidth. I'd use them in storage or over a slow link, not on the critical path."
