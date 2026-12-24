Two ideas keep this short:

- **One place checks for room.** Every write goes through `reserve`, so there's a single comparison to get right. Written as `size_ + n > capacity`, it can wrap round for a huge `n`. Subtracting on the other side can't.
- **Errors are sticky.** The caller doesn't check each field. That keeps encoding code readable, and nobody forgets a check in the middle.

The length isn't known until the body is written, so you leave a hole and go back to fill it. This is called **backpatching**. Formats with fixed-size messages don't need it.

Shifting works on any machine. With optimisation on, compilers often turn such a loop into one byte swap and one store, but `std::byteswap` (C++23) or `__builtin_bswap32` says it directly.

**Say it aloud:** "I write into memory the caller owns, so there's no allocation, and the same buffer goes straight to `send`."
