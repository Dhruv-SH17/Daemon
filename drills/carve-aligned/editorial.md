`align - 1` has ones in exactly the bits that must be zero. Adding it carries past the next multiple unless the address is already aligned, and the mask then clears the low bits.

Two traps:

- **Align the address, not the offset.** An offset of 32 is only aligned if the buffer itself starts on a boundary.
- **Check without adding.** `start + size > end` wraps for a huge `size`, and forming a pointer past the buffer is undefined behaviour anyway. Compare `size` with the room that's left.

**Say it aloud:** "I subtract what I've used from what I have, because that can't overflow. Adding an untrusted size can."
