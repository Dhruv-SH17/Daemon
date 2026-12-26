Nothing comes back, so the used part of the buffer is always one stretch from the start. One number describes it: how many bytes have gone. `allocate` returns the address at that point, then moves the number along. This is often called a bump allocator.

Two details are where people slip.

**The address.** The caller may store a `double` or a struct with one inside. If you hand out 5 bytes and then carry on from byte 5, the next address is no good for it. Rounding each size up to a multiple of 16 keeps every address on a multiple of 16, as long as the buffer starts on one. That's what `alignas(16)` is for: a plain array of bytes has no alignment of its own.

**The check.** `used_ + rounded > 4096` looks fine, but `size + 15` wraps round to a tiny number when `size` is close to the largest `std::size_t`. The caller is told that it has an enormous block. Compare `size` with what's left first, and the sum can't go wrong.

A call is O(1), and wastes at most 15 bytes.

**Say it aloud:** "I'll keep one offset. I round every size up to 16 so that any ordinary type can live there, and I compare before I add, so a silly size can't wrap round."

**A likely follow-up: what can't this do?** It can't take one piece back, because nothing records where a piece ends. It could only take everything back at once, by setting the offset to 0. For work with a clear end, such as handling one message, that's all you need.
